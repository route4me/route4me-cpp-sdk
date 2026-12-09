#include "SimulatedCurl.h"
#include <route4me.h>

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <optional>
#include <source_location>
#include <stdexcept>
#include <string>
#include <string_view>
#include <sys/resource.h>
#include <time.h>
#include <vector>

namespace {
using namespace simulated_curl;
constexpr unsigned records = 100;

void require(bool condition, std::source_location where = std::source_location::current())
{
    if (!condition) throw std::runtime_error("unexpected offline result at line " + std::to_string(where.line()));
}

std::int64_t nanos(clockid_t clock)
{
    timespec t{};
    require(clock_gettime(clock, &t) == 0);
    return static_cast<std::int64_t>(t.tv_sec) * 1000000000 + t.tv_nsec;
}

struct Time {
    std::int64_t cpu{}, wall{};
    static Time now() { return {nanos(CLOCK_PROCESS_CPUTIME_ID), nanos(CLOCK_MONOTONIC)}; }
    Time operator-(Time earlier) const { return {cpu - earlier.cpu, wall - earlier.wall}; }
    void add(Time other) { cpu += other.cpu; wall += other.wall; }
};

template<class F>
Time timed(F operation)
{
    const auto start = Time::now();
    operation();
    return Time::now() - start;
}

struct Sample { const char* name; Time time; };
std::vector<Sample> samples;

void lifecycle(bool oneShot)
{
    response = R"({"data":[]})";
    samples.push_back({"global_init", timed([] { CRoute4Me::init(); })});
    for (int cycle = 0; cycle < (oneShot ? 1 : 5); ++cycle) {
        std::optional<CRoute4Me> client;
        samples.push_back({cycle ? "warm_construct" : "first_construct",
                           timed([&] { client.emplace("fixture"); })});
        for (int i = 0; i < (oneShot ? 1 : 4); ++i) {
            const auto before = transfers;
            int rc;
            const auto elapsed = timed([&] { rc = client->get_vehicles_paginated_v5(); });
            require(rc == 0 && transfers == before + 1 && client->get_json_resp()["data"].isArray() && detached());
            samples.push_back({i ? "warm_call" : cycle ? "new_client_in_warm_process" : "first_call", elapsed});
        }
        samples.push_back({cycle ? "warm_destroy" : "first_destroy", timed([&] { client.reset(); })});
    }
    samples.push_back({"global_cleanup", timed([] { CRoute4Me::cleanup(); })});
}

struct Page {
    Json::Value options{Json::objectValue};
    std::string url, body;
};

std::vector<Page> makePages(unsigned perPage)
{
    std::vector<Page> pages(records / perPage);
    const std::string description(768, 'x');
    for (unsigned i = 0; i < pages.size(); ++i) {
        auto& page = pages[i];
        page.options["page"] = i + 1;
        page.options["per_page"] = perPage;
        page.url = "https://wh.route4me.com/modules/api/v5.0/vehicles/paginate?api_key=fixture&page=" +
                   std::to_string(i + 1) + "&per_page=" + std::to_string(perPage);
        page.body = "{\"current_page\":" + std::to_string(i + 1) + ",\"last_page\":" +
                    std::to_string(pages.size()) + ",\"data\":[";
        page.body.reserve(perPage * (description.size() + 64));
        for (unsigned j = 0; j < perPage; ++j) {
            if (j) page.body += ',';
            page.body += "{\"id\":" + std::to_string(i * perPage + j + 1) + ",\"description\":\"";
            page.body += description;
            page.body += "\"}";
        }
        page.body += "]}";
    }
    return pages;
}

struct Delivery {
    Page* page{};
    std::size_t chunkSize{}, bytes{}, callbacks{};
    bool interrupt{};
    Time start, end;
} delivery;

CURLcode stream(curl_write_callback recv, void* context)
{
    delivery.start = Time::now();
    auto& body = delivery.page->body;
    for (std::size_t off = 0; off < body.size();) {
        const auto len = std::min(delivery.chunkSize, body.size() - off);
        if (recv(body.data() + off, 1, len, context) != len) return CURLE_WRITE_ERROR;
        off += len;
        delivery.bytes += len;
        ++delivery.callbacks;
        if (delivery.interrupt) return CURLE_OPERATION_TIMEDOUT;
    }
    delivery.end = Time::now();
    return CURLE_OK;
}

class PageClient : public CRoute4Me {
public:
    using CRoute4Me::CRoute4Me;
    std::string_view raw() const { return m_raw_resp; }
};

long peakRssKiB()
{
    rusage usage{};
    require(getrusage(RUSAGE_SELF, &usage) == 0);
    return usage.ru_maxrss;
}

void traversal(PageClient& client, std::vector<Page>& pages, bool interrupt)
{
    Time setup, callbacks, finish, consume;
    const auto before = transfers;
    const auto baselinePeak = peakRssKiB();
    std::vector<unsigned> ids;
    ids.reserve(records);
    unsigned next = 1;
    std::size_t expectedBytes = 0, expectedCallbacks = 0;
    delivery.bytes = delivery.callbacks = 0;
    while (next != 0) {
        require(next <= pages.size() && transfers - before == next - 1);
        auto& page = pages[next - 1];
        delivery.page = &page;
        delivery.interrupt = interrupt && next == 2;
        const auto start = Time::now();
        const int rc = client.get_vehicles_paginated_v5(page.options);
        const auto end = Time::now();
        require(transfers - before == next && captured.method == "GET" && captured.url == page.url &&
                captured.payload.empty() && detached());
        if (delivery.interrupt) {
            require(rc == CRoute4Me::ERR_CURL_RESP && client.raw().empty() && client.get_json_resp().isNull());
            require(ids.size() == records / pages.size() && transfers - before == 2 &&
                    delivery.callbacks == expectedCallbacks + 1 &&
                    delivery.bytes == expectedBytes + std::min(page.body.size(), delivery.chunkSize));
            return;
        }
        require(rc == 0 && client.raw() == page.body);
        setup.add(delivery.start - start);
        callbacks.add(delivery.end - delivery.start);
        finish.add(end - delivery.end);
        expectedBytes += page.body.size();
        expectedCallbacks += (page.body.size() + delivery.chunkSize - 1) / delivery.chunkSize;
        const unsigned current = next;
        const auto& reply = client.get_json_resp();
        require(reply["current_page"].asUInt() == current && reply["last_page"].asUInt() == pages.size() &&
                reply["data"].isArray() && reply["data"].size() == records / pages.size());
        consume.add(timed([&] {
            for (const auto& vehicle : reply["data"]) ids.push_back(vehicle["id"].asUInt());
            next = current == reply["last_page"].asUInt() ? 0 : current + 1;
        }));
    }
    require(!interrupt && transfers - before == pages.size() && ids.size() == records &&
            delivery.bytes == expectedBytes && delivery.callbacks == expectedCallbacks);
    for (unsigned i = 0; i < ids.size(); ++i) require(ids[i] == i + 1);
    const auto peak = peakRssKiB();
    Time total = setup;
    total.add(callbacks); total.add(finish); total.add(consume);
    samples.insert(samples.end(), {{"through_mock_capture", setup}, {"delivery_and_callback", callbacks},
                                   {"after_delivery", finish}, {"caller_consumption", consume},
                                   {"requests_and_consumption", total}});
    std::cout << "pages records=" << ids.size() << " requests=" << transfers - before
              << " callback_bytes=" << delivery.bytes << " callbacks=" << delivery.callbacks
              << " prior_peak_rss_kib=" << baselinePeak << " peak_rss_kib=" << peak << '\n';
}
}

int main(int argc, char** argv)
{
    const auto entry = Time::now();
    try {
        require(argc >= 2);
        samples.reserve(40);
        const std::string_view mode(argv[1]);
        if (mode == "oneshot" || mode == "cycles") {
            lifecycle(mode == "oneshot");
            std::cout << "entry process_cpu_ns=" << entry.cpu << " monotonic_ns=" << entry.wall << '\n';
        } else {
            require(mode == "pages" && argc == 4);
            const std::string_view size(argv[2]), chunk(argv[3]);
            require((size == "100" || size == "25") && (chunk == "256" || chunk == "16384"));
            const unsigned perPage = size == "100" ? records : 25;
            delivery.chunkSize = chunk == "256" ? 256 : 16384;
            auto pages = makePages(perPage);
            CRoute4Me::init();
            {
                PageClient client("fixture");
                require(client.get_vehicles_paginated_v5() == 0); // Warm the client before comparing page sizes.
                streamResponse = stream;
                traversal(client, pages, false);
                if (pages.size() > 1) {
                    traversal(client, pages, true);
                    streamResponse = nullptr;
                    const auto before = transfers;
                    require(client.get_vehicles_paginated_v5() == 0 && transfers == before + 1 &&
                            client.raw() == response && detached());
                }
                streamResponse = nullptr;
            }
            CRoute4Me::cleanup();
        }
        for (const auto& sample : samples)
            std::cout << sample.name << " process_cpu_ns=" << sample.time.cpu << " wall_ns=" << sample.time.wall << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
