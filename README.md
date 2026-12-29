### Access Route4Me's logistics-as-a-service API using our C++ SDK
[![Native build and offline tests](https://github.com/route4me/route4me-cpp-sdk/actions/workflows/cmake-configure.yml/badge.svg)](https://github.com/route4me/route4me-cpp-sdk/actions/workflows/cmake-configure.yml)

### What does Route4Me do?
In layman's terms Route4Me solves complex variations of the [traveling salesman problem](https://blog.route4me.com/traveling-salesman-problem/) and the [vehicle routing problem](https://blog.route4me.com/vehicle-routing-problems-real-life-solutions/). In more technical terms, Route4Me solves HP-hard logistics problems that span several mathematical and scientific disciplines such as industrial engineering, operations research, algorithmic graph theory, computational geometry, combinatorial optimization, fleet management, field service management, [telematics](https://telematics.route4me.com/).

### What does the Route4Me SDK permit me to do?
This SDK makes it easier for you use the Route4Me API. The API has many features, including [route optimization](https://route4me.io/),  and the primary features are related to creating orders and then [creating optimally sequenced driving routes](https://route4me.com) for many drivers.

### Who can use the Route4Me SDK (and API)?
The service is typically used by organizations who must route many drivers to many destinations. In addition to route optimization for new (future) routes, the API can also be used to analyze historical routes, and to distribute routes to field personnel.

### Who is prohibited from using the Route4Me SDK (and API)?
The Route4Me SDK and API cannot be resold or used in a product or system that competes directly with Route4Me. This means that developers cannot resell route optimization services to other businesses or developers. However, developers can integrate our route optimization SDK/API into their software applications. Developers and startups are also permitted to use our software for internal purposes (i.e. a same day delivery startup).

### How does the API/SDK Integration Work?
A Route4Me customer, integrator, or partner incorporates the Route4Me SDK or API into their code base.
Route4Me permits any paying subscriber to interact with every part of its system using it’s API.
The API is RESTful, which means that it’s web based and can be accessed by other programs and machines
The API/SDK should be used to automate the route planning process, or to generate many routes with minimal manual intervention

### Do optimized routes automatically appear inside my Route4Me account?
Every Route4Me SDK instance needs a unique API key. The API key can be retrieved inside your Route4Me.com account, inside the Settings tab called API. When a route is planned, it appears inside the corresponding Route4Me account. Because Route4Me web and mobile accounts are synchronized, the routes will appear in both environments at the same time.

### Can I test the SDK with other addresses without a valid API Key?
No. The sample API key only permits you to optimize routes with the sample address coordinates that are part of this SDK.

### Does the SDK have rate limits?
The number of requests you can make per second is limited by your current subscription plan. Typically, there are different rate limits for these core features:
Address Geocoding & Address Reverse Geocoding
Route Optimization & Management
Viewing a Route

### What is the recommended integration architecture for the Route4Me SDK?
There are two typical integration strategies that we recommend.  Using this SDK, you can make optimization requests and then the SDK polls the Route4Me API to detect state changes as the optimization progresses. Alternatively, you can provide a webhook/callback url, and the API will notify that callback URL every time there is a state change.

### I don't need route management or mobile capabilities. Can I just use the route planning and route optimization API?
There are no additional costs to use the web interface or the mobile application to view your [optimized routes](https://support.route4me.com/route-planner-routes-list/), which mean that you can use only the API without paying extra
for our web app or mobile app.

### How fast is the route Route4Me Optimization Web Service?
Most routes having less than 200 destinations are optimized in 1 second or less. Larger routes having thousands of stops are split into their 
most reasonably optimal geographical regions, and then each of those regions is independently optimized in parallel. Whether you use polling or push,
you will be able to retrieve all the routes optimized that were created from a large optimization problem set.

### Can I disable optimization when planning routes?
Yes. You can send routes with optimization disabled if you want to conveniently see them on a map, or distribute them to your drivers in the order you prefer.

### Can the API be used for aerial vehicles such as drones or self-driving cars?
Yes. The API can accept lat/lng and an unlimited amount metadata per destination (e.g. altitude, weight, pieces, cubic dimension). The metadata will be preserved as passthrough data by our API, so that the receiving service or device will have access to critical data when our API invokes a webhook callback to the device.

### Are all my optimized routes stored permanently stored in the Route4Me database?
Yes. Unless your contract specificies otherwise, all routes are permanently stored in the database and are no longer accessible to you after your subscription is terminated. Route4Me auto-prunes route data
based on your subscription plan, with more expensive plans typically permitting a longer archival period.

### Can I incorporate your API into my mobile application that requires routing, navigation, or route planning?
Route4Me's route planning and optimization technology can only be added into applications that do not directly compete with Route4Me. 
This means the application’s primary capabilities must be unrelated to route optimization, route planning, or navigation.

### Can I pay you to develop a custom algorithm?
Yes

### Can I use your API and resell it to my customers?
White-labeling and private-labeling Route4Me is possible but the deal's licensing terms vary considerably based on customer count, route count, and the level of support that Route4Me should provide to your customers.

### Does the API/SDK have TMS or EDI, or EDI translator capabilities?
Yes

### Can the API/SDK send notifications back to our system using callbacks, notifications, pushes, or webhooks?
Because Route4Me processes all routes asynchronously, Route4Me will immediately notify the endpoint you specify as a route optimization job progresses through each state of the optimization. Every stage of the route optimization process has a unique stage id.

### Does the Route4Me API and SDK work in my country?
Route4Me.com, as well as all of Route4Me’s mobile applications use the Route4Me SDK’s and API.
Since Route4Me works globally, this means that all of Route4Me’s capabilities are available using the SDK’s in almost every country that has well digitized maps.

### Will the Route4Me API/SDK work in my program on Linux/*Nix/Kubernetes/Docker, Windows, Mac?
Customers are encouraged to select their preferred operating system environment. The Route4Me API/SDK will function on any operating system that supports the preferred programming language of the customer. At this point in time, almost every supported SDK can run on any operating system.

### Does the Route4Me API/SDK require me to buy my own servers?
Route4Me has its own computing infrastructure that you can access using the API and SDKs. Customers typically have to run the SDK code on their own computers and/or servers to access this infrastructure.

### Does Route4Me have an on-premise solution?
Route4Me does not currently lease or sell servers, and does not have on-premise appliance solution. This would only be possible in exceptionally unique scenarios.

### Does the Route4Me API/SDK require me to have my own programmers?
The time required to integrate the SDK can be as little as 1 hour or may take several weeks, depending on the number of features being incorporated into the customer’s application and how much integration testing will be done by the client. A programmer’s involvement is almost always required to use Route4Me’s technology when accessing it through the API.

### Installation and Usage

## Build

The SDK builds from source with CMake 4.5.1 or newer and a C++23 compiler.
Install the development packages for libcurl 8.23.0 or newer (with HTTPS support) and
JsonCpp 1.9.8 or newer. CMake discovers their headers and libraries. If they are
installed outside the standard locations, set `CMAKE_PREFIX_PATH` to the install prefix.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Hosted CI checks C23 and C++23 compiler modes on Fedora 45 with GCC 16.2 or
newer and glibc 2.44 or newer. It builds libcurl and JsonCpp with Ninja 1.13.2
or newer, then builds the SDK and examples with GNU Make 4.4.1 or newer and
runs the offline test suite.

The default standalone build writes the static library to `build/lib/`, builds the
examples, and registers offline tests. Disable examples with
`-DROUTE4ME_BUILD_EXAMPLES=OFF` or tests with `-DBUILD_TESTING=OFF`. Running an
API example separately requires credentials.

Each `CRoute4Me` instance owns a curl handle and stores the last request's
response and error state. Serialize calls on the same instance, including
access to its last response. Copy the parsed response before another call if
you need to keep its contents. Initialize the SDK before using clients and
call global cleanup after all clients have been destroyed.

The hosted build logs offline request measurements for a GET, two JSON POST
sizes and a multipart POST. Each JSON output line identifies the workload,
phase and sample count. The serial two-client workload compares four GETs per
warmed client in groups with the same calls alternating between clients. It
reverses the order of those patterns across samples and checks each client's
distinct key and last response. Only one transfer is active at a time.
The timing executable reports thread CPU quartiles
through simulated request capture and through completion. Both include work
done by the simulated transport. A separate executable counts direct libcurl
setup calls, transfers and submitted JSON bytes across the same sequence.
Construction, first use, repeated and alternating calls, transfer failure,
recovery and destruction are reported separately.

The vehicle pagination measurements compare valid options with rejected inputs,
including a bad sort pair at either end of an otherwise identical list. Each
workload runs with verbose mode enabled and disabled. The mock records the
libcurl verbose option without writing a transfer log. Rejected-call CPU covers
the SDK call until it returns the validation error. Accepted-call CPU includes
the simulated transfer and response processing. The fixture checks the exact
error message, transfer count and caller-visible response outside the timer.

On x86-64 Linux, the counting executable also reports `direct_new_calls` and
`direct_new_requested_bytes` for successful calls to ordinary scalar and
array `operator new` that reach the linker wrappers from SDK and fixture objects.
Allocations internal to shared libraries, aligned allocations and direct C
allocator calls are outside those counters.

The `performance` PR label also runs `StartupPageMeasurement` in fresh Linux
processes. The driver rotates six scenarios across 21 repetitions and reports
quartiles. The `entry` row measures elapsed time from launch to the start of
`main` and child process CPU consumed by that point. It includes launch,
scheduling, dynamic loading and static initialization. Filesystem caches stay
under operating-system control. The one-shot consumer initializes the SDK,
constructs one client, makes one request, destroys the client and cleans up.
The cycles scenario repeats client creation and measures both first and warmed
requests in one process. Each phase reports process CPU and elapsed time.
`launch_to_exit` includes result printing and the driver's subprocess overhead.

The four traversal scenarios consume the same 100 vehicle IDs in order through
`get_vehicles_paginated_v5` on a warmed client. The caller follows the recorded
last-page field, requesting one page of 100 or four pages of 25. Synthetic
responses are prepared before measurement and delivered in chunks of at most
256 or 16,384 bytes. Rows separate SDK entry through request capture, callback
delivery, response parsing and return, and caller consumption. Throughput uses
the sum of those intervals. Checks cover page URLs, transfer and callback counts,
the final record sequence, stopping on a second-page timeout, and recovery.
The RSS fields are the process high-water readings before and after traversal,
including the prepared replies. The response memory experiment below measures
live heap through teardown. Callback bytes count payload delivered to the SDK;
internal copying remains unmeasured.

The batch-create measurement rotates through 0, 1, 16 and 256 orders with
duplicates, UTF-8 text and nested fields. Fixture construction and comparison
run outside the timed call. An empty batch must fail before transfer. Accepted
batches must send the exact expected bytes, preserve the caller's array and
parse the same fixed response. The reported payload size describes bytes
submitted to the simulated transport. Internal copy traffic is unmeasured.

The opt-in route/address mode reuses `RequestSetupTiming` and `RequestSetupCounts`
with the `route-address` argument. It rotates 0, 1, 16 and 256 addresses in
separate sparse and dense cases across 32 samples. Addresses include duplicate
entries, UTF-8, nested fields, wide integers, omitted values, null, false, zero
and embedded NUL text. The ordinary `RouteConstructionRequestTest` checks the
same matrix once, including malformed replies, transfer errors and recovery.
Empty address arrays keep the existing behavior: one optimization POST.

Rows separate `CAddressArray` construction from an existing JSON array, repeated
`add_address` calls, a diagnostic body-assembly copy, `FastWriter` serialization,
and the actual `run_optimization` call. Preparation controls are checked against
the same address order and exact expected JSON. The paired prebuilt-body control
calls the existing protected transport with the identical body/query already
assembled; it is a diagnostic fixture, not a proposed public replacement.
Both request arms warm up before the matrix; their order alternates per sample.
Their difference includes wrapper
validation, query setup and body assembly, so it does not isolate copying alone.
Assembly and serialization rows provide separate observations of those costs.
Both request arms verify byte-identical requests, caller-owned inputs and the
same fixed reply; response size does not grow with address count.

CPU and elapsed quartiles include each measured operation, with request-capture
boundaries separating preparation from the fixed reply. Paired control/public
ratios use parts per million (1,000,000 means equal time). Counts run separately;
the existing direct-new counter excludes allocations internal to shared JsonCpp
and libcurl. `payload_bytes` measures serialized output, not internal bytes copied.
This workload does not establish SIMD suitability or an avoidable copy; a
production change requires a separate justified candidate and comparison.

The optimization-body candidate avoids the temporary deep address-tree copy
inside `run_optimization`. It retains an owned parameter copy, removes the same
two query parameters, and uses FastWriter for each value of the fixed
`addresses`/`parameters` object. Addresses are borrowed only during synchronous
serialization; existing transport, response and staged subclass form behavior
remain unchanged. `OptimizationBodyRequestTest` checks exact bytes, aliases,
form consumption and URL/serialization/transfer failure cleanup in ordinary CI.

Performance-labeled PRs and manual native-workflow runs compare the actual public
call against SDK commit `650e43ab4ed16de4bab3fa81bdaa0da2349ad415` using the same
`RequestSetupMeasurement.cpp` and release toolchain on one worker. The separate
`ROUTE4ME_ROUTE_ASSEMBLY_BASELINE_DIR` CMake option builds both SDKs and a consumer
compiled with the baseline headers but linked to the candidate. After their
golden regressions and an empty-selection rejection,
`python3 test/compare_route_assembly.py BASELINE_EXECUTABLE CANDIDATE_EXECUTABLE`
runs 32 alternating baseline/candidate process pairs. Each process rotates the
same eight sparse/dense cardinalities and makes 32 timed public calls per case.
It reports raw paired CPU/elapsed totals and candidate/baseline quartiles.
Preparation controls still run outside public-call timers; synthetic response
and request capture costs are included. This comparison does not count internal
JsonCpp copy bytes or measure production/network throughput, and it makes no
automatic speedup decision.

The batch-copy experiment builds the same `BatchCopyMeasurement.cpp` against
the candidate SDK and the pinned pre-change SDK at
`cacf7bc64f42a976e169e24da45bdb83afad9be0`, on the same hosted worker with the
same release flags and dependencies. This historical comparison is opt-in:
add the `performance` label to a pull request or manually dispatch the native
workflow. Ordinary pushes and unlabeled pull requests skip the comparison;
`BatchOrderRequestTest` remains part of ordinary offline CI. The comparison
uses 32 paired blocks at each of
0, 1, 16 and 256 orders, rotating sizes and alternating which arm runs first.
Each arm warms up outside timing, then checks 128 calls. Construction, process
startup and verification are excluded; timings include the simulated transport's
own request copies. The zero-order case measures rejection and must make no
transfer. JSON records contain each pair and quartiles of candidate/baseline
ratios scaled by 1,000,000; a ratio of 1,000,000 means equal elapsed time.
Thread CPU and monotonic elapsed times are separate. No speed threshold is
used, and these measurements do not measure internal copy bytes, total
allocations or service latency. The regression also compiles a consumer with
the pinned pre-change headers and links it against the candidate SDK.

### Historical response callback measurements

On pull requests labeled `performance`, the Linux build compares the original
response callbacks before and after [the buffer change](https://github.com/route4me/route4me-cpp-sdk/pull/119).
Both receive identical 16 KiB of synthetic JSON in 64 or 1,024 chunks. Each
callback's output must retain all bytes seen to that point. This probe runs
separately from the published request timings.

For each callback, Valgrind Lackey records guest memory accesses. The observer
reports loads inside the old logical prefix and stores inside the corresponding
prefix of the returned buffer. Access-byte totals include overlapping accesses.
`corresponding_offsets_observed` counts offsets both loaded and stored, once
per offset per callback. Rows distinguish moved and in-place buffers. A
positive control forces relocation past a live neighboring allocation. A
second control grows a block within its existing allocation and checks for
zero prefix traffic. The observer discards the private trace and prints only
aggregate counts.

These observations describe the isolated callbacks under instrumentation.
They establish range coverage and preserved content. Source-to-destination
data flow, allocator padding, query construction and hardware bus traffic
are outside this measurement. Native allocator placement may differ.

The same opt-in job runs a separate DHAT copy profile for each pinned query
builder. The golden URLs have 1, 17 or 257 emitted members, with the original
mixture of escaped text, booleans and integers. Both builders receive the
same empty string and ignored array as well. The probe verifies the complete
URL and unchanged options. Reported totals add the lengths of copy operations
intercepted under the builder's attribution frame. Each run independently
verifies and excludes a deliberate 257-byte copy in that frame. Inlined
loads and stores, hidden runtime copies and physical bus traffic are outside
the counters. Only aggregate results are printed.

### Offline response memory measurements

The direct-response-parser comparison PR builds the pinned SDK at
`871db83bfb9024d7fefb00a354ab0739102c2777` and its candidate with the same
fixture, dependencies and `RelWithDebInfo` flags on one hosted runner.
Sixteen process pairs alternate arm order across one-route, eight-route,
4,096-route and mixed recovery workloads. Logs retain each pair's SDK-call
wall time and report paired ratios, quartiles and how many pairs favor the
candidate. Separate Massif runs report allocation and memory observations.
The compatibility fixture checks both libraries and also links a consumer
compiled with the pinned headers against the candidate. This comparison runs
for the named PR branch or a manual workflow dispatch; successful checks do not
establish a speedup.

Pull requests labeled `performance` and manual runs of the native build
measure a strict v5 route read with synthetic JSON delivered in chunks.
Separate processes run small responses, a large response,
and a mixed sequence with failures and recovery. Each phase reports delivered
payload bytes and the size and capacity of the SDK's raw response buffer.
The native run times the SDK call and records process RSS from Linux
`smaps_rollup` between requests.

The second run uses Valgrind Massif. Its phase totals include live heap bytes
and blocks (`curB`, `curBk`) and cumulative allocations and frees across the
process. The log includes the selected peak heap snapshot (0.5% peak tolerance)
and its allocation stacks. Compare live bytes at client creation, after each
request sequence, and after destruction. RSS includes allocator arenas, code
and mappings, so it can stay elevated after live heap allocations fall.

The separate `ResponseOwnershipMeasurement` target reuses those workloads on
hosted x86-64 Linux without timing or RSS sampling. It counts completed JsonCpp
copy/move assignments directly referenced by the static SDK whose destination
is the client's response member, separating null resets from value publication.
The bindings are calibrated before observation. It also records accepted body
callbacks/bytes and whether the final raw response keeps the request buffer's
storage identity. These are observed SDK ownership operations, not a count of
allocator-internal copying, string-growth relocation, or copies inside JsonCpp.
The current callback appends each accepted chunk once; shared storage is an
allocation handoff, not a measured byte move. The PR-specific step and manual
workflow dispatch retain these counts separately from the timing/heap profiles.

### Offline serial client reuse

`ClientReuseWorkloadTest` checks client and credential isolation in ordinary
offline CI. The `performance` label or a manual native-workflow run also compares
a newly constructed client per request with one client per configured caller.
Both policies issue the same synthetic vehicle GETs, serially, with distinct
dummy keys and caller/sequence markers. The matrix has 1, 2 and 8 callers and
0, 1, 8 and 64 requests per caller. Zero repetitions construct no clients and
make no transfers. No concurrent use of a client is exercised or promised.

The release executable runs 32 paired samples per cell, alternating which policy
runs first. Process-global libraries are warmed before the matrix; each measured
client is new. Thread CPU and monotonic wall clocks cover construction, requests
and destruction, excluding fixture setup and verification. Request time includes
the simulated transport and JSON parsing. JSON records report each pair, quartiles,
cold/warm request CPU, and requests per summed timed lifecycle second. This
throughput excludes the gaps between timed operations and is not network or
service throughput. No speed threshold or new cache is introduced.

A separate RelWithDebInfo executable runs under Massif for 1/8 callers and
1/64 repetitions. Snapshots report raw response size/capacity, live heap bytes
and blocks, cumulative allocations/frees and peak heap stacks. Each sequence
drains, receives a streamed 64 KiB outlier, recovers to a small response, handles
malformed/empty/failed replies, recovers again, destroys clients and performs
global cleanup. The isolated policy has no live clients between requests.
Totals cover the whole instrumented process, including libcurl, JsonCpp and
fixture bookkeeping; live bytes after destruction are not automatically leaks.
No timing is recorded under Massif. The producer uses fixed-size chunks and
does not retain a second large response fixture.

The hosted stage runs `build/test/ClientReuseMeasurement timing`, then builds
`ClientReuseProfile` with the same dependencies and runs
`bash test/measure-client-reuse.sh build-memory/test/ClientReuseProfile OUTPUT_DIR`.
The workflow logs the tested revision, compiler, dependency and Valgrind versions.
This fresh-versus-reused lifecycle comparison is separate from the existing
two-warmed-client grouped/alternating-call measurement.

### Legacy endpoints

The public header records **April 1, 2027** as the deprecation date for methods
that use legacy endpoints. These methods remain callable after that date.
To have the compiler identify those calls during migration, enable warnings on
your application target.

```cmake
target_compile_definitions(my_application PRIVATE ROUTE4ME_WARN_LEGACY_ENDPOINTS=1)
```

The diagnostic includes the deprecation date. Warnings are opt-in so applications
that treat warnings as errors can migrate at their own pace.

| Legacy operations | Migration guidance |
| --- | --- |
| Vehicle lists, including unversioned pagination | Use `get_vehicles_paginated_v5` for v5 pagination. Its query fields and response shape differ. Vehicle CRUD uses the v5 create, get, update and delete methods. |
| Member reads and writes through `/api.v4/user.php` | Use the team-user methods for v5 listing, lookup, creation, updates and deletion. |
| Contacts and group searches through `/api.v4/address_book.php` | Select the v5 contact, bulk or group operation that fits the request. Several bulk writes return asynchronous jobs. |
| Activity reads and logging through `/api/get_activities.php` | Use `get_activity_feed` or `log_activity` with the activity-feed request fields. |
| Legacy route export and rename, v3 resequencing, older route pagination and fallback reads | Use `export_route_v5` for v5 export. For other operations, compare the request fields and result format before migrating. |
| Member-session expiry through `/datafeed/session/expire_session.php` | This operation targets the supplied member session. |
| Depot territory creation through `/depot.php/territory/api/v1.0/territory/` | Existing callers can continue submitting their multipart vendor and store fields with `create_depot_territory`. |
| Territory CRUD and listing through `/api.v4/territory.php` | For the v5 list, use `get_territories` and choose whether to include addresses. |
| Order CRUD, listing and search through `www.route4me.com/api.v4/order.php` | Compare the v5 order methods with the fields and response shape your application uses. |
| Route notes, the matching destination read in `get_address`, and v4 custom note types | For v5 notes, use `create_note_v5` or `get_notes_by_destination_v5`. V5 custom types have their own request and response fields. |
| Legacy optimization queue and lookup, address insertion, reoptimization and removal requests | For settings and address updates, compare `update_optimization` with the existing request. The legacy queue and lookup methods retain their original response handling. |

`TerritoryOperations` demonstrates territory updates, automatic-territory job
creation, job status and result retrieval, and the v5 territory list. Set
`ROUTE4ME_API_KEY` in the environment, then select exactly one operation; running
the example without arguments prints its usage. For example:

```bash
./build/test/TerritoryOperations update TERRITORY_ID territory-update.json
./build/test/TerritoryOperations create automatic-territories.json
./build/test/TerritoryOperations status JOB_ID
./build/test/TerritoryOperations result JOB_ID
./build/test/TerritoryOperations list 1
```

The create payload is a JSON object with `addresses` containing objects with
string `id` and numeric `lat` and `lng`; `mode` defaults to `0` and `params`
defaults to `[]`. For example, `automatic-territories.json` can contain:

```json
{"addresses":[{"id":"1","lat":39.86374,"lng":-86.199121}],"mode":0,"params":[]}
```

Job status is retrieved once per invocation. These examples are built in CI;
only the offline request tests are registered with CTest. The existing
`get_all_territories()` continues to use the v4 territory endpoint.

For avoidance zones, call `get_avoidance_zones_v5()` to list zones from the
v5 API. Set `ROUTE4ME_API_KEY` and run `./build/test/ListAvoidanceZones`
for the complete example. Existing calls to `get_avoidance_zones()` use v4.

In a CMake client, use `add_subdirectory(path/to/route4me-cpp-sdk)` and
`target_link_libraries(your_target PRIVATE route4me)`. This propagates the
SDK header path and both link dependencies. When upgrading from the bundled
JsonCpp, rebuild consumers with the same JsonCpp headers and library as the SDK.
`Json::Value` is part of the public interface.

Route4Me API C++ client comprises 2 core files:

* src/route4me.cpp - api calls/wrappers
* include/route4me.h - defines and class interfaces

and additional source files test/*.cpp containing exhaustive samples for each section of Route4Me API:

## Route and destination operations

`update_address(route_id, destination_id, body)` sends an unchanged JSON object
to `PUT /api.v4/address.php`, with the route ID, destination ID and constructor
API key in the query. It supports ordinary address fields and the .NET request
shape `{"custom_fields":{"Customer":"Example"}}`. No field names or nested
values are rewritten or inferred from the response schema.

`update_route(route_id, body, options)` adds scalar query options to the existing
route update operation. For example, an empty body with
`{"reoptimize":true,"remaining":true}` requests reoptimization of remaining
stops. The explicit route ID and constructor key override corresponding options.
Null, array and object query values are rejected; numeric values retain their
full width. Caller objects, array order and duplicate entries remain unchanged.
The existing two-argument and destination-specific overloads retain their
interfaces and behavior.

Manual resequencing uses the same route update operation with an `addresses`
array containing `route_destination_id` and `sequence_no`, for example:
`{"addresses":[{"route_destination_id":123,"sequence_no":2},{"route_destination_id":456,"sequence_no":1}]}`.
The Node optimization body `{"disable_optimization":"0","optimize":"Time"}`
also uses that existing PUT operation.

`resequence_route(route_id, optimize, disable_optimization)` calls
`GET https://api.route4me.com/api.v3/route/reoptimize_2.php`. It sends the
optimization criterion unchanged and the disable flag as `0` or `1`; the
default flag is false. This operation changes the route despite using GET.
These new interfaces reject HTTP errors, empty responses, invalid or ambiguous
JSON, and API `errors` responses. Server JSON remains available unchanged;
inspect operation-specific result fields such as `status` when present.

The existing methods also support route tracking history (`get_route` with
`device_tracking_history=1`), one route destination (`get_address`), the first
page of routes (`get_multiple_routes`, limit 10 and offset 0), and deletion of
one or more comma-separated route IDs (`delete_route`).

`remove_route_destination(route_id, destination_id)` removes one destination
from the specified route with `DELETE https://api.route4me.com/api.v4/route.php`.
Both IDs are required. The request sends `route_id` and `route_destination_id`
in the query with the constructor API key and `format=json`. The JSON response
contains a boolean `deleted` field. The method returns `ERR_API` when the
service reports `deleted: false`. The older `remove_address_from_route`
method uses `/api.v4/address.php`. [Official cURL request](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/Linux/Route/remove_route_destination_by_id.sh)
and [Go response definition](https://github.com/route4me/route4me-go-sdk/blob/725323655d28f11dfdd58fa0ae76a93db9989994/routing/routing.go#L302).

Set `ROUTE4ME_API_KEY` and select one action:

```text
RouteOperations tracking ROUTE_ID
RouteOperations list
RouteOperations get-address ROUTE_ID DESTINATION_ID
RouteOperations remove-route-destination ROUTE_ID DESTINATION_ID
RouteOperations delete-routes ROUTE_ID_1,ROUTE_ID_2
RouteOperations update ROUTE_ID BODY.json [QUERY.json]
RouteOperations update-address ROUTE_ID DESTINATION_ID BODY.json
RouteOperations resequence ROUTE_ID Time [0|1]
```

Update, resequence and delete actions change account data. Without arguments,
the example only prints usage. Hosted tests use simulated transport and dummy
credentials to verify the new operations and existing request behavior.

### Moving and deleting destinations with multipart forms

`move_route_destination(to_route_id, destination_id, after_destination_id)`
posts `to_route_id`, `route_destination_id` and the optional
`after_destination_id` to
`https://api.route4me.com/actions/route/move_route_destination.php`.
Omit the last argument to leave placement to the service. IDs are nonempty
strings, so full-width destination IDs do not need conversion through `int`.

`delete_route_destinations(ids)` posts a comma-separated `route_destination_ids`
field to `https://api.route4me.com/actions/route/delete_route_destination.php`
with `format=json` in the query. Supply a nonempty JSON array of positive
integers or positive decimal strings. Floating-point values, zero, negatives,
embedded separators and invalid entries reject the entire request before any
transfer. Input order, repeated IDs and decimal string spelling are preserved.

Both methods use the multipart variant in the
[public PHP request definitions](https://github.com/route4me/route4me-php-sdk/blob/cae844c1b64852447acc6c50fe08b0c09ab909b6/src/Route4Me/Address.php#L199).
The constructor API key remains in the query. libcurl supplies the multipart
boundary, and `Accept: application/json` requests a JSON response. These calls
reject HTTP failures, empty replies and invalid/ambiguous JSON; received result
fields remain available unchanged through `get_json_resp()`. Existing form
operations and their response behavior remain unchanged.

Set `ROUTE4ME_API_KEY` and choose one action. Both change route destinations:

```text
DestinationForms move TO_ROUTE_ID DESTINATION_ID [AFTER_DESTINATION_ID]
DestinationForms delete IDS.json
```

For example, `IDS.json` can contain `[12345,"5000000000"]`. Running without
arguments prints usage. Hosted offline tests capture MIME fields and verify
form/header cleanup on success and failure, without contacting Route4Me.

## Optimization operations

The existing `get_optimization(id)`, `get_optimizations(states, limit, offset)`,
`add_address_to_optimization(body, id, reoptimize)`, `reoptimize(id)` and
`remove_optimization(body)` retain their interfaces and request behavior.
Deletion uses `{"optimization_problem_ids":["id-1","id-2"]}`; destination
insertion uses `{"addresses":[...]}`.

`update_optimization(id, body, options)` sends a JSON object unchanged to
`PUT /api.v4/optimization_problem.php`. Optional scalar query options include
`reoptimize`, `redirect`, `device_type` and `route_destination_id`. It preserves
caller data, nested values, nulls, array order and duplicates. Numeric query
values retain their full width. The explicit optimization ID and constructor
API key override corresponding options. Existing optimization endpoints are
unchanged.

The three new methods reject non-success HTTP status codes, empty replies,
malformed or ambiguous JSON, and API error objects. They clear earlier response
data before sending a new request; existing methods retain their behavior.

Use that same update operation for settings, order-bearing addresses and an
individual destination; these are different payloads of the same endpoint:

| Operation | JSON body | Query options example |
| --- | --- | --- |
| Change settings and reoptimize | `{"parameters":{"route_name":"Updated route"}}` | `{"reoptimize":true}` |
| Link an order | `{"addresses":[{"order_id":12345,"address":"Fixture stop","lat":40.0,"lng":-74.0}]}` | `{"redirect":false,"device_type":"web"}` |
| Update a destination | `{"first_name":"Updated","last_name":"Name"}` | `{"route_destination_id":67890}` |

`get_hybrid_optimization("2027-01-02", -330)` sends `target_date_string` and
`timezone_offset_minutes` to
`GET https://api.route4me.com/api.v4/hybrid_date_optimization.php`.

`predict_optimization_time(body)` sends the supplied JSON object to
`POST https://api.route4me.com/api.v4/predict-optimization-time.php`. A typical
body contains `parameters` and an `addresses` array, just as an optimization
request does. The server's prediction response is exposed unchanged through
`get_json_resp()`. The documented .NET and Java prediction methods use this same
endpoint; no separate `/optimization_prediction` request is introduced.

Set `ROUTE4ME_API_KEY` and select one operation in `OptimizationOperations`:

```text
OptimizationOperations update OPTIMIZATION_ID BODY.json [QUERY.json]
OptimizationOperations add-addresses OPTIMIZATION_ID BODY.json [0|1]
OptimizationOperations reoptimize OPTIMIZATION_ID
OptimizationOperations remove IDS.json
OptimizationOperations route-id OPTIMIZATION_ID
OptimizationOperations hybrid YYYY-MM-DD TIMEZONE_MINUTES
OptimizationOperations hybrid-depots OPTIMIZATION_ID DEPOTS.json keep|replace
OptimizationOperations predict BODY.json
```

`add_hybrid_optimization_depots(id, depots)` adds the supplied array of depot
address objects to one hybrid optimization. It keeps existing depots by default.
Pass `true` as the third argument or select `replace` in the example to request
their removal. Read the returned status object with `get_json_resp()`.

The route-ID action uses the existing `get_route_q` method with
`optimization_problem_id` and `wait_for_final_state=1`, then reads the first
`routes[].route_id`. It makes one request, does not poll, and keeps the complete
response available. An empty route array produces no route ID. Missing,
malformed or ambiguous route data produces an example error. Running the example without
arguments prints usage; CI builds it and tests only its usage and offline
request/response fixtures, with no provider calls.

## Creating a Simple Route

```c++
    // global init
    CRoute4Me::init(); // need this to use libcurl global init
    // create an api wrapper object
    CRoute4Me route("11111111111111111111111111111111");
    // define a problem that we are to solve
    Json::Value params(Json::objectValue);
    params["route_name"] = "Single Driver Round Trip";
    params["algorithm_type"] = CRoute4Me::TSP;
    params["remote_ip"] = 0;
    params["member_id"] = 1;
    params["route_time"] = 0;
    params["route_max_duration"] = 86400;
    params["optimize"] = "Distance";
    params["distance_unit"] = "mi";
    params["travel_mode"] = "Driving";
    params["store_route"] = 1;
    params["device_type"] = "web";
    params["vehicle_capacity"] = 1;
    params["vehicle_max_distance_mi"] = 10000;
    params["directions"] = 1;
    // read addresses from a json file
    Json::Value addr;
    ifstream inf("addr.json");
    inf >> addr;
    // query to solve the optimization problem, defined in params
    if(route.run_optimization(addr, params) == 0)
    {
        // use Json::StyledWriter instead of Json::FastWriter for a human friendly output
        cout << "Single driver round trip:" << endl << Json::FastWriter().write(route.get_json_resp()) << endl;
    }
    else
    {
        // there is an error code and an error message in a human friendly format
        cout << "Err: " << route.get_err_code() << ": " << route.get_err_msg() << endl;
    }
    // global cleanup
    CRoute4Me::cleanup(); // need this to use libcurl global cleanup
```

To remove a single route destination from an optimization, set
`ROUTE4ME_API_KEY` and run
`./build/test/RemoveOptimizationDestination OPTIMIZATION_ID ROUTE_DESTINATION_ID`.
The SDK call is `remove_address_from_optimization(destination_id, optimization_id)`.

## Receive status of the pending optimization problems

```c++
    const char *KEY = "11111111111111111111111111111111";
    // global init
    CRoute4Me::init();
    // create an api wrapper object
    CRoute4Me route(KEY);
    if(route.get_route_q() == 0)
    {
        Json::Value opt_lst = route.get_json_resp()["optimizations"];
        if(opt_lst.isArray())
        {
            std::cout << "Key = " << KEY << "; Optimization problems are:" << endl;
            for(unsigned i = 0; i < opt_lst.size(); i++)
            {
                string id = opt_lst[i]["optimization_problem_id"].asString();
                int state = opt_lst[i]["state"].asInt();
                cout << "    " << id << " in state " << state << endl;
            }
        }
    }
    else
    {
        cout << "Err: " << route.get_err_code() << ": " << route.get_err_msg() << endl;
    }
    // global cleanup
    CRoute4Me::cleanup();
```

## Single-address geocoding

`geocode_address(address)` sends one nonempty address to
`GET https://api.route4me.com/api/address.php`, with `format=json`,
`detailed=true` and the constructor API key in the query. Address text is
URL encoded without normalization. This follows the
[Java request definition](https://github.com/route4me/route4me-java-sdk/blob/40e714958b7eddff351ec92de58939f24fb47974/src/main/java/com/route4me/sdk/services/geocoding/GeocodingManager.java#L105).

The method returns received JSON unchanged through `get_json_resp()` and the
raw response through `get_raw_resp()`. It accepts JSON arrays and objects,
reports HTTP errors, empty responses, invalid/ambiguous JSON and API `errors`,
and makes one request with no automatic retry. Inspect the returned matches
or operation-specific status fields. Existing batch/reverse geocoding and
rapid street-data methods keep their separate endpoints and behavior.

Build the examples, set `ROUTE4ME_API_KEY`, and run:

```text
SingleAddressGeocoding "123 Example Street"
SingleAddressGeocoding autocomplete "123 Example" true false
```

Without arguments the example prints usage. Hosted CI uses the shared
simulated transport and synthetic responses to check encoding, response
handling and isolation from existing calls, without contacting the service.

`calculate_distance(start, end)` sends the two address strings to
`GET /api/distance.php` as the `start` and `end` query parameters. Read the
original response text with `get_raw_resp()`. The service can reply with a
distance or a text diagnostic for an invalid address. The SDK reports HTTP
and transfer failures through its usual error code. Run
`SingleAddressGeocoding distance "10 Main St" "20 Main St"` to print the text.

`autocomplete_address(text, include_address_book, include_orders)` retrieves
matching suggestions for partial address text. It sends the two flags as
`include_ab` and `include_orders` to `GET /autocomplete.php`. The first flag
includes address-book entries and the second includes orders. Read suggestions
through `get_json_resp()`. [Public request example](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/Windows/Other/autocomplete_address.bat).

## Rapid street data

Use the existing street-data methods to list addresses, fetch a record by
ID, or filter by postal code and house number. Postal codes and house numbers
are strings, so leading zeros are preserved.

```cpp
sdk.get_all_streets();                         // All street data
sdk.get_all_streets(10, 5);                    // 10 results starting at offset 5
sdk.get_street_address(123);                   // Single record with ID 123
sdk.get_street_address(AddressData{"00601", ""});    // Postal code
sdk.get_street_address(AddressData{"00601", "17"});  // Postal code and house number
sdk.get_street_address(AddressData{"00601", ""}, 5, 10); // Offset 5, limit 10
```

The collection method takes `(limit, offset)`. The filtered overload takes
`(address, offset, limit)`. Omit both numbers to leave pagination out of the
request. After each successful call, read the response with `get_json_resp()`.

## Save previously geocoded addresses

`save_geocoded_addresses(optimization_problem_id)` persists previously geocoded
temporary addresses to the address book. It sends POST
`https://api.route4me.com/api/address_book/save_geocoded.php` with the
constructor's API key in the query and a JSON body such as:

```json
{"optimization_problem_id":"00000000000000000000000000000000"}
```

Supply the nonempty temporary optimization problem ID from the preceding
geocoding operation. It is serialized as a JSON string, preserving leading
zeros and escaping special characters. This method makes one save request;
it does not upload, geocode, retry or poll.

A zero return code requires a successful HTTP response containing boolean
`status:true`. `status:false` returns `ERR_API`; a missing or non-boolean status
returns `ERR_JSON`. HTTP failures, empty replies, malformed or ambiguous JSON
and API `errors` retain the existing error conventions. Read the response with
`get_json_resp()` and `get_raw_resp()`; parsed status/error details are retained.
Existing upload and geocoding methods keep their behavior.

Build the examples, set `ROUTE4ME_API_KEY` in the environment and explicitly
select the save action:

```text
./build/test/SaveGeocodedAddresses save TEMPORARY_OPTIMIZATION_ID
```

This action changes the address book. With no arguments the example only
prints usage. Hosted CI builds it and runs deterministic request, status,
failure and client-reuse regressions through the shared simulated transport,
without provider calls.

## File uploads and geocoding

Set `ROUTE4ME_API_KEY` before running the `UploadFile` example. Run
`UploadFile upload stops.csv` to send the file as multipart data. Use the
returned upload ID with `UploadFile preview UPLOAD_ID` to inspect it, then
`UploadFile geocode UPLOAD_ID` to request geocoding. For an array of address
objects in a JSON file, use `UploadFile addresses rows.json` to upload the
rows directly to temporary geocoding storage.

Use `UploadFile team FILE [TAGS]` to upload a team file. The SDK method
`upload_team_file(file_path)` sends the file contents as a multipart
`upload_file` field to `POST /modules/api/v5.0/team/files`, using the
constructor API key. The overload `upload_team_file(file_path, tags)`
adds a text part named `tags`. An explicitly empty string sends an empty part.

Read the complete reply with `get_json_resp()`. The published schema permits
a JSON string, and the saved spreadsheet upload example returns a JSON object
with file details. The command prints a completion message after a successful
upload. [Team files schema](https://github.com/route4me/route4me-json-schemas/blob/af8c169776ecf14fd9d565ba0ea411dcdae358a3/API5/team-files.json) · [Spreadsheet upload example](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/API_5/Windows/UploadFIles/upload_excel_file.bat)

## Activity feed

`get_oa_activity_event(event_id)` reads one event from
`https://oa.route4me.com/api/v1/feed/event/{event_id}`. The identifier is encoded
as one path segment. `get_oa_activity_feed()` reads `/api/v1/feed/all`; its
filtered overload accepts integer `from_ts` and `trim_ts` (Unix seconds),
nonnegative integer `offset` and `limit`, string `type`, and boolean `hidden`.
The filter object is left unchanged. Unknown filters are rejected, and the
constructor's API key takes precedence over `api_key` in the filter object.
Responses retain the server's JSON structure, including `data` and `metadata`.
HTTP errors and invalid JSON return SDK errors. Each call makes one request;
neither method changes event visibility or fetches subsequent pages.

Set `ROUTE4ME_API_KEY` and select an explicit read in the `OAActivityFeed`
example. With no arguments it prints usage without reading a key or contacting
the service:

```text
OAActivityFeed event EVENT_ID
OAActivityFeed list
OAActivityFeed list filters.json
```

For example, `filters.json` can contain
`{"from_ts":1526649668,"trim_ts":1529328068,"offset":0,"limit":25,"hidden":false}`.
The API-key query and OA hostname follow the official
[event example](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/Windows/Route4Me%20OA/Activity%20Feed/Feed_activity_event.bat)
and [list example](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/Windows/Route4Me%20OA/Activity%20Feed/Feed_all_activity.bat).
The list's `hidden` filter selects events; it is separate from the historical
`hide` operation, which changes event visibility and is not exposed here.

`get_account_activities(offset, limit)` reads one page of the v5 account feed
at `/modules/api/v5.0/activity/feed`. The default is 30 records starting at
offset 0. Run the `ActivityFeed account` example to retrieve the first page.

`get_activity_feed()` reads `/api.v4/activity_feed.php`. Its filtered overload
accepts a `Json::Value` object without changing it. Use `activity_type` to select
an activity type, or combine it with `route_id` for route-specific events.
Optional filters include `limit`, `offset`, `team` (the string `"true"`), `member_id`,
`device_id`, `start`, `end` and `activity_message`. The SDK supplies the API key
from the client constructor. Additional non-null scalar query fields are passed
through; arrays, objects and null values are rejected.

`log_activity(route_id, activity_type, message)` posts a JSON object to the same
v4 endpoint. Use `"user_message"` to log a custom message. Existing activity
methods continue to use `/api/get_activities.php`.

The `ActivityFeed` example is compiled with the other examples and is not
registered as a test. Running it without arguments only prints usage. To make a
request, set `ROUTE4ME_API_KEY` in your environment and select a mode:

```text
ActivityFeed list
ActivityFeed type user_message
ActivityFeed route ROUTE_ID delete-destination
ActivityFeed log ROUTE_ID user_message "A custom activity message"
```

The `log` mode creates an activity. Offline CI tests capture requests without
calling Route4Me or reading an API key.

## Destination visit and departure status

Set `ROUTE4ME_API_KEY` before running the `DestinationStatus` example.
Member updates take a member ID and an address ID. Detected updates take
a route destination ID. Pass `true` to set a flag or `false` to clear it.

```bash
./build/test/DestinationStatus member-visited ROUTE_ID ADDRESS_ID true MEMBER_ID
./build/test/DestinationStatus member-departed ROUTE_ID ADDRESS_ID true MEMBER_ID
./build/test/DestinationStatus detected-visited ROUTE_ID DESTINATION_ID false
./build/test/DestinationStatus detected-departed ROUTE_ID DESTINATION_ID false
```

Three additive methods expose the separately documented request variants:

| Method | Request |
| --- | --- |
| `mark_address_visited_action(route_id, address_id, visited, member_id)` | PUT `https://api.route4me.com/actions/address/update_address_visited.php` |
| `mark_address_departed_get(route_id, address_id, departed[, member_id])` | GET `https://api.route4me.com/api/route/mark_address_departed.php` |
| `mark_address_visited_get(route_id, address_id, visited[, member_id])` | GET `https://api.route4me.com/actions/address/update_address_visited.php` |

All send the constructor API key, route ID, address ID and a `1`/`0` flag in
the query, with no request body. Member IDs retain their signed 64-bit width;
the three-argument GET overloads omit `member_id`. Route and address IDs
must be nonempty and are URL encoded. Each method makes one request without
following redirects or retrying.

The [Node visited request and response validator](https://github.com/route4me/route4me-nodejs-sdk/blob/16eea06670dda25fd48e630a18daf045b59c3d93/src/resources/addresses.js#L5)
and [.NET departed request](https://github.com/route4me/route4me-net-core/blob/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/Route4MeManager.cs#L3371)
use an object with boolean `status`. A zero SDK return code requires
`status:true`; `status:false` returns `ERR_API`, and a missing or non-boolean
status returns `ERR_JSON`. Parsed error details and the raw response remain
available. HTTP errors, empty replies and malformed or ambiguous JSON are
rejected. The existing member and detected status methods keep their original
request paths and response behavior.

The Go SDK also documents a PUT to `https://www.route4me.com/api/route/mark_address_visited.php`.
Use `mark_address_visited_put(route_id, address_id[, member_id])` to mark
a destination visited. It sends `is_visited=1` and `format=json` in the
query with an empty JSON object in the body. A positive member ID is optional.
The method expects HTTP 200 and a boolean `status` in the response.
[Go request implementation](https://github.com/route4me/route4me-go-sdk/blob/725323655d28f11dfdd58fa0ae76a93db9989994/routing/routing.go#L127-L145)

The `DestinationStatusVariants` example requires an explicit operation and
changes the destination once. Without arguments it only prints usage:

```text
DestinationStatusVariants visited-action ROUTE_ID ADDRESS_ID true MEMBER_ID
DestinationStatusVariants visited-put ROUTE_ID ADDRESS_ID
DestinationStatusVariants departed-get ROUTE_ID ADDRESS_ID false
DestinationStatusVariants departed-get ROUTE_ID ADDRESS_ID true MEMBER_ID
DestinationStatusVariants visited-get ROUTE_ID ADDRESS_ID true MEMBER_ID
```

GET visited returns an integer affected-address count, as shown in the
[official cURL response fixture](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/UseCase/DynamicArrivalAndDepartureTimes/mark_address_as_visited_RESPONSE.json).
The count is retained in `get_json_resp()` without coercion. A nonnegative count,
including zero, succeeds; a negative, fractional or non-integer response returns
`ERR_JSON`. Inspect the count to see how many addresses changed. Scalar parsing is enabled only for this request;
the other methods keep their object-response requirements. The v5 route-status
and route-stop-status APIs are separate operations.

## Route schedules

`get_schedule_calendar()` reads the schedule calendar. The filtered overload
accepts date strings (`date_from_string`, `date_to_string`), integer `member_id`
and `timezone_offset_minutes`, and boolean `orders`, `ab` and `routes_count`.
The timezone offset is sent exactly as supplied. Filters and update bodies are
left unchanged, and the constructor supplies the API key.

The recurring schedule methods use
`https://wh.route4me.com/modules/api/v5.0/recurring-routes`:

| Method | Request |
| --- | --- |
| `update_schedule(id, data)` | `PUT /schedules/{id}` with an object body |
| `get_route_schedules()` | `GET /route-schedules` |
| `update_route_schedule(route_id, data)` | `PUT /route-schedules/{route_id}` with an object body |
| `delete_route_schedule(route_id)` | `DELETE /route-schedules/{route_id}` |
| `delete_route_schedule_items(route_id)` (deprecated) | Same request as `delete_route_schedule(route_id)` |

`delete_route_schedule` removes the schedule and keeps the route. The service
answers `{"status":true}`. `delete_route_schedule_items` is deprecated: it now sends
the same request and returns the same response, so call `delete_route_schedule`
instead. With `ROUTE4ME_WARN_LEGACY_ENDPOINTS=1` the compiler names the replacement.

The `RouteSchedules` example is built but not run by CI. Without arguments it
prints usage. Set `ROUTE4ME_API_KEY` before selecting `calendar`, `list`,
`update-schedule`, `update-route` or `delete-route`. Calendar
filters and update bodies can be read from JSON files; for a routes-count
calendar, use `{"routes_count":true}`. Update and delete modes change stored data.
The SDK does not expose a bulk schedule deletion operation or a documented
route-specific calendar filter.

## Vehicle profiles

The v5 vehicle-profile methods use
`https://wh.route4me.com/modules/api/v5.0/vehicle-profiles`:
`create_vehicle_profile(data)`, `get_vehicle_profiles()`,
`get_vehicle_profiles(filters)`, `get_vehicle_profile(id)`,
`delete_vehicle_profile(id)` and `update_vehicle_profile(id, data)`.
Updates use PATCH. Create and update accept JSON objects and preserve the caller's
fields; profile identifiers are encoded as one URL path component.

The filtered list accepts non-null scalar query options, including
`with_pagination`, `page` and `per_page`. It preserves supplied names and values
without inserting pagination defaults. Arrays, objects and null option values are
rejected; empty string values are omitted by the shared query encoder.
Every request uses the API key from the client constructor.
The existing `get_vehicles(offset, limit)` method keeps its original endpoint.

The `VehicleProfiles` example prints usage when run without arguments. Set
`ROUTE4ME_API_KEY` in the environment to run one operation:

```text
VehicleProfiles list [FILTERS_JSON_FILE]
VehicleProfiles create PROFILE_JSON_FILE
VehicleProfiles get PROFILE_ID
VehicleProfiles update PROFILE_ID CHANGES_JSON_FILE
VehicleProfiles delete PROFILE_ID
```

Create, update and delete change account data. The example is built with the
other examples; it is not registered as a test. Offline tests capture requests
without contacting Route4Me or reading credentials.

## Vehicle capacity profiles

Capacity profiles use the separate
`https://wh.route4me.com/modules/api/v5.0/vehicle-capacity-profiles` resource.
Use `create_vehicle_capacity_profile(data)` for POST, `get_vehicle_capacity_profiles()`
for GET, and `get_vehicle_capacity_profile(id)`,
`update_vehicle_capacity_profile(id, data)` and `delete_vehicle_capacity_profile(id)`
for GET, PATCH and DELETE on `/{id}`. IDs must be nonempty and are URL encoded.
The constructor's API key is sent in the query. These methods return server JSON
through `get_json_resp()` and report HTTP and malformed-response failures.

Create and update preserve the supplied JSON object. Typical capacity fields
are `name`, `max_volume`, `max_weight`, `max_items_number`, `max_revenue`,
`max_volume_unit` and `max_weight_unit`. These are capacity limits, distinct from
the commercial attributes managed by `get_vehicle_profiles()` and
`update_vehicle_profile()`.

The list overload accepts an object of non-null scalar query options. For example,
`{"page":1,"per_page":25,"max_volume":99.99}` selects a page and a capacity value.
Option names are sent as provided: `per_page` is not renamed to `perPage`, and
no pagination defaults or aliases are inserted. Numeric values retain their
full width, booleans are sent as `true`/`false`, and empty strings are omitted.
The documented `filters` parameter is a JSON-encoded string. For example,
`{"page":1,"per_page":25,"filters":"{\"search_query\":\"van\"}"}` sends that
string with URL encoding. A nested `Json::Value` object is not converted to this
string automatically. Nested `order_by` arrays are not supported by this overload.
The no-argument overload leaves pagination to the service; neither overload
automatically fetches subsequent pages.

Set `ROUTE4ME_API_KEY` and run exactly one selected action:

```text
./build/test/VehicleCapacityProfiles list
./build/test/VehicleCapacityProfiles list options.json
./build/test/VehicleCapacityProfiles create capacity.json
./build/test/VehicleCapacityProfiles get 123
./build/test/VehicleCapacityProfiles update 123 changes.json
./build/test/VehicleCapacityProfiles delete 123
```

For example, `capacity.json` can contain
`{"name":"Delivery van","max_volume":20,"max_volume_unit":"cu m","max_weight":1000,"max_weight_unit":"kg","max_items_number":50,"max_revenue":5000}`.
Create, update and delete change account data. Without arguments the example
only prints usage. Hosted CI builds it and runs offline request tests with
synthetic credentials, sharing the simulated transport with the order-field
regressions. No provider calls are made by the tests.

## Updating simulation depots and jobs

`DepotUpdate depot ID FIELDS.json` and `DepotUpdate job ID FIELDS.json` send
multipart PUT requests with `ROUTE4ME_API_KEY` in the form. Supply string
values to preserve the spelling of amounts and rates. A depot update requires
`name` and accepts `cost_per_driver_per_hour`, `cost_per_vehicle_per_hour`,
`onetime_fee` and `recurring_fee`. A job update accepts `fuel_cost_per_gallon`,
`annual_inflation` and `miles_per_gallon`. The SDK preserves successful response
bytes in `get_raw_resp()`. The published service description gives HTTP 200 for
both updates and leaves the success body unspecified.

## Submitting a depot simulation with CSV files

Set `ROUTE4ME_API_KEY` and run `DepotSimulation DEPOTS.csv LOCATIONS.csv FIELDS.json`
to submit the two CSV files in one multipart request. In `FIELDS.json`, use
unprefixed names and string values, such as `{"name":"Weekday simulation","hours":"8"}`.
The SDK sends those text fields as `simulation.name` and `simulation.hours`.
Read the returned job identifier from `sdk.get_json_resp()["result"]["job"]`.
The file formats and other simulation fields are shown in the [pinned CSV simulation example](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Windows/Depot%20API/optimization_simulation_create.bat).

## Address book groups

`get_address_book_groups()` lists groups with a GET request to
`https://wh.route4me.com/modules/api/v5.0/address-book/groups`. It uses the
constructor's API key, sends no body or pagination defaults, and exposes the
server JSON through `get_json_resp()`.

Set `ROUTE4ME_API_KEY` and run `./build/test/GetAddressBookGroups --list` to make
one request. Running the example without arguments prints usage. CI builds the
example and runs request tests with synthetic credentials, without contacting
the service. The existing v4 contact methods keep their current behavior.

`filter_address_book_groups_v5(selection)` returns addresses matching v5
group rules. Use `GetAddressBookGroups --filter-v5 RULES.json` with a JSON
object such as the following:

```json
{
  "rules": {
    "condition": "AND",
    "rules": [{"id": "address_1", "field": "address_1", "type": "string", "input": "text", "operator": "contains", "value": "Louisville"}],
    "valid": true
  },
  "fields": ["address_id", "address_alias"],
  "order_by": [["address_alias", "asc"]]
}
```

The method submits one POST to `/address-book/groups/filter/all` and returns
the server JSON, including the list of matching addresses. To select routed
or unrouted addresses, pass `routed` or `unrouted` as the second SDK argument
or after the file name on the command line.

### V4 address book groups

The v4 group methods use `https://api.route4me.com/api.v4/address_book_group.php`.
Set `ROUTE4ME_API_KEY` to use the corresponding `GetAddressBookGroups` commands.

| SDK call | Example arguments |
| --- | --- |
| `get_address_book_groups_v4(offset, limit)` | `--list-v4 0 20` |
| `get_address_book_group_v4(id)` | `--get-v4 GROUP_ID` |
| `create_address_book_group_v4(data)` | `--create-v4 GROUP.json` |
| `update_address_book_group_v4(id, data)` | `--update-v4 GROUP_ID CHANGES.json` |
| `delete_address_book_group_v4(id)` | `--delete-v4 GROUP_ID` |
| `get_address_book_group_contacts_v4(id, fields)` | `--contacts-v4 GROUP_ID FIELDS.json` |
| `search_address_book_groups_v4(selection, app_version)` | `--search-v4 SEARCH.json [APP_VERSION]` |

Listing retrieves one page. The group lookup sends the ID in the query.
Create and update take JSON objects and preserve nested fields such as
`filter`. Update and delete send the explicit `group_id` in the JSON body.
The server response is available from `get_json_resp()`.

To retrieve contacts from a saved group, supply its ID and a field array such as
`["address_id","address_alias"]`. This sends both in the JSON body to
`/api/address_book/get_search_group_addresses.php`. To search using group rules,
supply a JSON object containing `filter` and optional `fields`, `offset` and
`limit`. This submits a POST to `/api.v4/address_book.php`; the optional
`app_version` goes in the query string.

To look up contacts by a custom field using a saved group, create a group
with the following fields. Replace `tier` and `gold` with the field name
and value to match.

```json
{
  "group_name": "Gold customers",
  "group_color": "92e1c0",
  "filter": {
    "condition": "OR",
    "rules": [{"id": "custom_data.tier", "field": "custom_data.tier", "operator": "contains", "value": "gold"}]
  }
}
```

Pass that object to `create_address_book_group_v4`. After success, use the
returned `group_id` with `get_address_book_group_contacts_v4` and the fields
`["address_id"]`. Save the lookup result or error before the next SDK call
replaces it. If the group was created solely for this lookup, delete it
with `delete_address_book_group_v4` after consuming the results, including
when the lookup fails. Keep the ID if deletion fails so the caller can retry.

## Proof-of-delivery workflows

These methods use `https://wh.route4me.com/modules/api/v5.0/workflows`
with the constructor API key in the query:

| Method | Request |
| --- | --- |
| `create_pod_workflow(data)` | POST collection with the supplied JSON object |
| `get_pod_workflows()` / `get_pod_workflows(options)` | GET one page from the collection |
| `get_pod_workflow(guid)` | GET `/{guid}` |
| `update_pod_workflow(guid, data)` | PUT `/{guid}` with the supplied JSON object |
| `delete_pod_workflow(guid)` | DELETE `/{guid}` with no body |

The [Node resource](https://github.com/route4me/route4me-nodejs-sdk/blob/16eea06670dda25fd48e630a18daf045b59c3d93/src/resources/proof-of-delivery-workflow.js),
[PHP endpoint constant](https://github.com/route4me/route4me-php-sdk/blob/cae844c1b64852447acc6c50fe08b0c09ab909b6/src/Route4Me/V5/Enum/Endpoint.php)
and [.NET manager](https://github.com/route4me/route4me-net-core/blob/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/Managers/PodWorkflowManagerV5.cs)
agree on these five operations. The historical `/pod-workflows` and `/api.v5`
catalog labels are not separate supported routes. Item GUIDs must be nonempty;
they are encoded as one path component, preserving caller text.

Create/update bodies are copied unchanged, including `workflow_id`,
`root_member_id`, `is_enabled`, `is_default`, `title`, `done_actions`,
`failed_actions`, nested action options and additional fields. The service
validates workflow field requirements. The path GUID does not replace a
`workflow_id` in the caller's body.

List options are integer `per_page`, string `cursor` and `search_query`, and
`order_by` as an array of two-string pairs such as
`[["title","asc"],["last_updated_timestamp","desc"]]`. Sort pairs use indexed
query names, preserving their order and duplicates. Full-width integers are
not narrowed; the service validates limits and sort directions. Other option
names are rejected, and an `api_key` option cannot override the constructor
key. The SDK does not follow `next_page_cursor` automatically.

Create/get/update preserve the full object with its `data` object; listing
preserves its `data` array, cursor, counts and other fields. DELETE follows the
.NET `StatusResponse` model: boolean `status: true` succeeds, false returns
`ERR_API`, and missing or non-boolean status returns `ERR_JSON`. Complete
responses remain available through the usual accessors. Empty replies, HTTP
errors and malformed JSON remain failures; no empty-204 contract or automatic
retry is inferred.

Set `ROUTE4ME_API_KEY` and run `PodWorkflows list [OPTIONS.json]`, `get GUID`,
`create WORKFLOW.json`, `update GUID WORKFLOW.json` or `delete GUID`.
Writes require the corresponding explicit command; the example does not run a
create/update/delete sequence automatically. No arguments print usage only.
Hosted regressions use the shared offline transport, with no provider calls.

## Draw a page of OA participants or telematics connections

`draw_oa_plain_participants(start, length, draw)` and
`draw_oa_telematics_connections(start, length, draw)` select one page on
`https://oa.route4me.com`. Each sends a multipart/form-data POST with the
constructor API key in the query. The form carries the zero-based starting row
(`start`), requested row count (`length`) and request counter (`draw`) as
decimal integers. The public arguments use `Json::Int64`.
[Participant request](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Participants/User_participants_draw.sh),
[connection request](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Participants/User_teleamtics_connections_draw.sh).

Read the complete reply with `get_json_resp()`. The page rows are in the
`data` array alongside top-level `recordsTotal`, `recordsFiltered` and `draw`.
Set `ROUTE4ME_API_KEY` and select one command. The example prints the row
count because connection records can contain credentials.

```text
OAAccountDraw participants draw START LENGTH DRAW
OAAccountDraw connections draw START LENGTH DRAW
```

## Operational Assessment reads and API keys

`detect_oa_stops(trace_data)` sends a vehicle trace to `POST /api/v1/stops/detect`
on the OA host. The JSON body accepts the `trace` array of point arrays and
settings such as `max_distance` and `vehicle_median_int`. Retrieve the full
response with `get_json_resp()`. `OAStopDetection TRACE.json` prints the
number of detected stops and reads the account key from `ROUTE4ME_API_KEY`.

The OA route-data proxy has three separate reads, all using GET with the
constructor API key in the query:

| Method | Literal URL |
| --- | --- |
| `get_oa_route_data(route_id)` | `https://oa.route4me.com/api/v1/route-data-proxy/{route_id}` |
| `get_oa_actual_route_data(analyzed_route_id)` | `https://oa.route4me.com/api/v1/route-data-proxy/actual/{analyzed_route_id}` |
| `get_oa_combined_route_data(analyzed_route_id)` | `https://oa.route4me.com/api/v1/route-data-proxy/combined/{analyzed_route_id}` |

Identifiers and the constructor key must be nonempty. IDs remain strings and
are encoded as one path component, including leading zeros and reserved bytes.
The methods use the literal OA host and query authentication in the pinned
[cURL scripts](https://github.com/route4me/route4me-curl/tree/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Route%20Data%20Proxy).
The [request schemas](https://github.com/route4me/route4me-json-schemas/blob/af8c169776ecf14fd9d565ba0ea411dcdae358a3/oa/RD_proxy_route_get.json)
also document query API keys, although their descriptions name `api.route4me.com`;
the wrappers do not switch hosts or authentication forms.

Planned and actual replies are complete objects. Their directions, addresses,
vehicle information, coordinates, timestamps, raw tracks, costs, compressed
paths and extension fields remain untouched. The combined reply preserves its
`data` and `metadata` objects, including scenario-keyed routes, savings, depot
polygons and links. Those two properties are optional in the
[combined response schema](https://github.com/route4me/route4me-json-schemas/blob/af8c169776ecf14fd9d565ba0ea411dcdae358a3/oa/RD_proxy_combined_route_get_response.json);
the SDK checks their object types only when present. It does not require every
field from an example or infer units beyond the received values.

Complete parsed and raw replies remain available. HTTP errors, empty bodies,
malformed/ambiguous JSON, API `errors` and incorrect response shapes fail with
existing SDK error codes. No links or storage URLs are followed, and no
secondary requests or retries are added. These calls do not replace the
existing v4 route or tracking-history methods.

Set `ROUTE4ME_API_KEY`, then run `OARouteData planned ROUTE_ID`,
`OARouteData actual ANALYZED_ROUTE_ID` or `OARouteData combined ANALYZED_ROUTE_ID`.
No arguments print usage only. Hosted CI exercises synthetic offline request,
response/error and reuse fixtures, including isolation from OA token calls.

`get_oa_detected_routes(member_id, timestamps)` sends one GET to
`https://oa.route4me.com/api/v1/audit/members/{member_id}/detected-routes`.
The member ID is a JSON integer; the options object must contain integer
`timestamp_from` and `timestamp_to`. Signed and unsigned 64-bit values are
preserved without floating-point conversion. No positivity or interval-order
restriction is inferred from the published schema.

`get_oa_detected_route(member_id, internal_route_id)` reads the item path below
that collection. Its overload with a timestamp object permits either timestamp
or both to be omitted. The internal route ID is a nonempty string encoded as
one path component. The [published item example](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Audit/Audit_members_detected_route_get.sh)
uses a hexadecimal text ID, although the request schema labels it an integer;
numeric text is also accepted. The response schema likewise describes that ID
as a string. The literal OA host and query API key follow the executable
examples, rather than inferring an alias from the schemas' api.route4me.com
descriptions.

Both methods use the nonempty constructor API key; an `api_key` option cannot
override it. Other than the two timestamps, query options are rejected. Inputs
are unchanged. Both the [list example](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Audit/Audit_members_detected_routes_get.sh)
and the saved item response return an object containing a `data` array, including
an empty array when applicable. The full object, records, ordering, duplicates,
metadata and unknown fields are preserved. Strict HTTP, JSON and API errors
remain errors; a missing or non-array `data` returns `ERR_JSON` while retaining
the parsed reply. These reads do not retry or fetch additional results.

The pinned [list request schema](https://github.com/route4me/route4me-json-schemas/blob/af8c169776ecf14fd9d565ba0ea411dcdae358a3/oa/Audit_members_detected_routes_get.json)
requires both timestamps; the [item request schema](https://github.com/route4me/route4me-json-schemas/blob/af8c169776ecf14fd9d565ba0ea411dcdae358a3/oa/Audit_members_detected_route_get.json)
has no required timestamp list. Set `ROUTE4ME_API_KEY`, then run
`OADetectedRoutes list MEMBER_ID FROM TO` or
`OADetectedRoutes get MEMBER_ID INTERNAL_ROUTE_ID [FROM TO]`.
No arguments print usage only. Hosted regressions use the shared offline
transport and synthetic response records; no provider request is made.

`get_oa_depots(member_id, algo_id)` lists OA depots with a required nonempty
string member ID and an optional string algorithm ID. Omitting `algo_id`, or
passing an empty string, omits that filter. `get_oa_depot(depot_id)` reads one
nonempty depot ID, encoded as one path component. The methods send GET to
`https://oa.route4me.com/api/v1/depot/` and `/api/v1/depot/{depot_id}` respectively,
with the nonempty constructor API key in the query. Identifiers remain strings,
preserving leading zeros and avoiding numeric narrowing.

The pinned [list](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/Linux/Route4Me%20OA/Depots/Depots_get_list.sh)
and [single-depot](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/Linux/Route4Me%20OA/Depots/Depots_get_depot.sh)
examples establish these literal OA-host URLs and query authentication. The
[list schema](https://github.com/route4me/route4me-json-schemas/blob/af8c169776ecf14fd9d565ba0ea411dcdae358a3/oa/Depots_get_list.json)
requires `member_id` and makes `algo_id` optional. Schema descriptions name
`api.route4me.com`; these wrappers follow the explicit OA examples without
switching hosts or authentication forms.

The list response retains its `data` array (including an empty list), while a
single response retains its `data` object and separate `metadata`. Both preserve
polygon/depot values, nested algorithm parameters, unknown fields and the raw
body. They use strict HTTP/JSON/API errors and reject a response with the wrong
data envelope. No links are followed or additional pages requested. These OA
reads are distinct from `get_address_book_depots_v5()`.

The `OAAnalysisReads` example supports `monitor START LENGTH TS_FROM TS_TO`,
`report REPORT_ID`, `member MEMBER_ID`, `original ROUTE_ID` and
`analyzed ROUTE_ID`. These OA GET requests use `ROUTE4ME_API_KEY` and preserve
the full JSON object in `get_json_resp()`. Report and summary calls accept an
optional object with integer flags `show_savings`, `show_business_summary`,
`show_location_analysis_summary`, `show_location_analysis` and
`show_detailed_routes_analysis`. Member and original-route summaries also accept
`from_ts` and `trim_ts`.

Set `ROUTE4ME_API_KEY`, then run `OADepots list MEMBER_ID [ALGO_ID]` or
`OADepots get DEPOT_ID`. No arguments print usage only. Hosted CI uses synthetic
offline request/error/reuse fixtures and the example's no-argument usage.

Use `OAStatistics RESOURCE FROM_TS TRIM_TS` to read grouped counts for GPS
tracks, analysis sessions, detected depots, routes, destinations, detected stops
and telematics connections. Run it without arguments to list the resource names.
Each SDK method accepts optional string filters `group_period`, `filter_name`
and `filter_value`. Depot counts also accept `group_field` and `distinct`.
Route creation accepts `algorithm_type`. The response retains the `data` array.

Download an OA member analysis report with
`download_oa_analysis_report(member_id, from_ts, trim_ts, format)` or compare
routes with `download_oa_routes_comparison_report(analyzed_route_id, format)`.
Both accept CSV and XLS. Member reports also accept PDF. Pass lowercase format
names and read the bytes with `get_raw_resp()`. With `ROUTE4ME_API_KEY` set,
`OAAnalysisDownloads member MEMBER_ID FROM_TS TRIM_TS xls` and
`OAAnalysisDownloads compare ANALYZED_ROUTE_ID csv` print the download size.

OA report settings use the constructor API key and the OA `/api/v1/report/settings/`
endpoint. Run `OAReportSettings get USER_ID` to read settings, `create SETTINGS.json`
to submit a JSON object with optional `user_id` and `settings`, or `delete USER_ID`
to remove that user's settings. The SDK exposes the full JSON reply with
`get_json_resp()`.

`get_oa_system_algos()` lists system algorithms using GET
`https://oa.route4me.com/api/v1/algos/` with the constructor API key in the query.
This is the literal host and trailing-slash path from the pinned
[cURL example](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/Linux/Route4Me%20OA/System%20Algos/System_algos_get.sh#L5).
The [request schema](https://github.com/route4me/route4me-json-schemas/blob/af8c169776ecf14fd9d565ba0ea411dcdae358a3/oa/System_algos_get.json)
also documents query API-key authentication, although its description names the
`api.route4me.com` host. This wrapper follows the explicit OA example and does
not switch between hosts or authentication forms.

The [response example](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/Linux/Route4Me%20OA/System%20Algos/System_algos_get_RESPONSE.json)
and [response schema](https://github.com/route4me/route4me-json-schemas/blob/af8c169776ecf14fd9d565ba0ea411dcdae358a3/oa/System_algos_get_response.json)
describe an object with a `data` array of algorithms, including `algo_id`,
`algo_name`, nested `algo_params`, `created_at` and `detection_type`. The method
retains the full JSON and raw response, including unknown fields. An empty data
array is valid. HTTP errors, empty bodies, malformed/ambiguous JSON, API errors
and an object without a data array return existing SDK error codes. It makes one
request and does not follow links. A nonempty constructor key is required.

Set `ROUTE4ME_API_KEY` and run `OASystemAlgos list`. No arguments print usage
without a request. Hosted CI checks the example's usage and offline synthetic
requests, including reuse after an OA administrator-token call. The existing
OA API-key management methods below retain their separate authentication.

`get_oa_telematics_connections(pagination)` reads
`https://oa.route4me.com/api/v1/user/telematics-connections`, while
`get_oa_participant_telematics_connection(participant_id, connection_id)` reads
`/api/v1/user/participants/{id}/telematics-connection/{id}` on the same host.
Both send GET requests with the constructor's API key in the query. For a list,
supply any integer `offset` or `limit` you need, for example `{"offset":0,"limit":10}`.
Read the complete reply with `get_json_resp()`. Its `data` field holds an array
for a list and an object for a single connection.
[List request](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Participants/User_telematics_connections_get.sh),
[participant connection request](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Participants/User_participant_telematics_connection_get.sh).

Set `ROUTE4ME_API_KEY` and run `OAConnectionReads list [PAGINATION.json]` or
`OAConnectionReads get PARTICIPANT_ID CONNECTION_ID`. The example prints a
count or completion message because a connection record can contain credentials.

OA administrators can call `get_oa_api_keys(oa_token, offset, limit)` and
`create_oa_api_key(oa_token, user_id)` on the OA service. Omit both pagination
arguments for the default list, or pass `-1` to omit either one independently.
Creation sends the string user ID in a JSON object. These requests use the
explicit OA token in the `x-auth-token` header. They suppress verbose transfer
output and send each request once.

Read the response's `data` array or created record with `get_json_resp()`.
Set `ROUTE4ME_OA_AUTH_TOKEN` and run `OAApiKeys list` to print the number
of returned records. `OAApiKeys create USER_ID` issues a real key when run
with authorized credentials and prints only the outcome.
[OA list example](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/Linux/Route4Me%20OA/API%20Keys/ApiKeys_get_list.sh)
and [OA create example](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/Linux/Route4Me%20OA/API%20Keys/Apikeys_apikey_create.sh).

## OA user deactivation

`deactivate_oa_user_admin(id)`, `deactivate_oa_user_affiliate(id)`,
`deactivate_oa_participant(id)` and `deactivate_oa_user_vendor(id)` send one
PATCH to `https://oa.route4me.com/api/v1/user/{role}/{id}`, with role paths
`admins`, `affiliates`, `participants` and `vendors`, respectively. Each uses
the constructor API key in the query, encodes the string ID as one path
component, and sends the constant JSON body `{"is_active":false}`. The pinned
[admin](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Windows/Route4Me%20OA/User/User_admin_deactivate.bat),
[affiliate](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Affiliates/User_affiliate_deactivate.sh),
[participant](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Participants/User_participant_deactivate.sh)
and [vendor](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Vendors/User_telematics_vendor_deactivate.sh)
examples establish the routes and query authentication. Their payload files
contain `true`, which activates according to the
[schema](https://github.com/route4me/route4me-json-schemas/blob/af8c169776ecf14fd9d565ba0ea411dcdae358a3/oa/User_admin_deactivate_data.json);
these deactivation methods send `false`.

For an explicit manual request, set `ROUTE4ME_API_KEY` and run
`OAUserDeactivation deactivate {admin|affiliate|participant|vendor} USER_ID`,
choosing one role. The example prints only completion or a numeric SDK error.
With no arguments it prints usage and makes no request; hosted CI registers
only that usage invocation.

## Depot service

The `DepotService` example lists its commands with no arguments. It reads the
depot API description, channel, jobs, job views, routes and job downloads on
`apps.route4me.com`. Use `get_raw_resp()` for downloaded bytes and
`get_json_resp()` for the JSON reads. Set `ROUTE4ME_API_KEY` for the job list,
individual job lookup, depot routes or deletion. `DepotService delete JOB_ID`
deletes the job and expects an empty HTTP 204.

## Telematics gateway

`register_telematics_member(member_id)` calls the v4 gateway registration endpoint
using the constructor's API key. The returned gateway API token is used by
`get_telematics_connections(api_token)`,
`get_telematics_connection(api_token, connection_token)`,
`create_telematics_connection(api_token, data)`,
`update_telematics_connection(api_token, connection_token, data)` and
`delete_telematics_connection(api_token, connection_token)`.
These calls use `https://api.route4me.com/api.v4/telematics/connections.php` with
the supplied tokens in the query; they do not add the constructor's API key.
Tokens must be nonempty and are URL encoded. Create and update send JSON objects
unchanged, including any vendor credential fields and `validate_remote_credentials`
option. API responses are available through `get_json_resp()`.

`get_telematics_gateway_connections(api_token)` lists connections at the separate
production gateway, `https://production-api-telematics.route4me.com/api/connections`,
using the same token query authentication. Choose `gateway-list` in the example
to call this endpoint instead of the v4 connection list.

`get_telematics_gateway_connection(api_token, connection_token)` reads one
connection from the same gateway. It sends the connection token as one encoded
URL path segment and the API token in the query. The reply is a JSON object or
JSON `null`. Set `ROUTE4ME_TELEMATICS_API_TOKEN` and
`ROUTE4ME_TELEMATICS_CONNECTION_TOKEN`, then run `Telematics gateway-get`.
The example prints whether the connection was found.

`get_telematics_connections_v5(page, per_page, connection_token)` reads one
page from `GET https://wh.route4me.com/modules/api/v5.0/telematics/connections`
using the constructor's API key. Pages start at 1 and `per_page` accepts 1 to
100. `Telematics list-v5` defaults to page 1 with 10 records per page. Use
`Telematics list-v5 2 25` for explicit pagination and optionally set
`ROUTE4ME_TELEMATICS_CONNECTION_TOKEN` to select a connection. Success requires
HTTP 200 with a JSON array. The example prints only its size because individual
records can contain credentials. [API reference](https://integrate.route4me.com/reference/list-telematics-connections)
and [official cURL example](https://github.com/route4me/route4me-curl/blob/5494a590060fd2fa25c130a59f797adfda410582/API_5/Linux/Telematics/get_connections.sh).

`get_telematics_connection_vehicles(api_token, connection_token)` and
`get_telematics_vehicle_locations(api_token, connection_token)` read the vehicle
and location arrays for one connection at `/api/connections/{token}/vehicles`
and `/api/connections/{token}/vehicles/locations` on that production gateway.
`resync_telematics_vehicles(api_token, connection_token)` sends the documented
GET request to `/api/connections/{token}/vehicles/resync`. A JSON object with
string `status: "OK"` acknowledges that request; it does not prove that resync
has completed. Other status strings return `ERR_API`; missing or non-string
status values return `ERR_JSON`. All three methods require nonempty tokens,
encode the connection token as one path segment, and send only `api_token` in
the query. They preserve the full reply in `get_json_resp()`, reject HTTP/JSON
errors and empty replies, and do not retry or poll.

These paths and response forms follow the official cURL
[vehicle request](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Telematics/Windows/Telematics%20Calls/get_telematics_connections_vehicles.bat),
[location request](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Telematics/Windows/Telematics%20Calls/get_telematics_vehicles_locations.bat),
and [resync reply](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Telematics/Windows/Telematics%20Calls/resync_telematics_vehicles_RESPONSE.json).

`get_telematics_errors(api_token, page, limit)` retrieves one page of connection
errors from `GET /api/errors` on the production telematics gateway. Supply a
one-based page and a positive limit. The response includes the `data` array
and the server's pagination fields. `Telematics errors 1 25` prints the
number of records on the requested page.

`get_telematics_vendors_info(api_token)` calls the token-authenticated
`/api.v4/telematics/vendors.php` endpoint for gateway vendor connection information.
This differs from the public vendor catalog at `telematics.route4me.com`.

`sync_pending_telematics_data(data)` posts an unchanged JSON object to
`https://wh.route4me.com/modules/api/v5.0/vehicles/sync/pending`, using the
constructor's API key. Supply `vehicle_alias`, `r4m_telematics_gateway_connection_id`
and `r4m_telematics_gateway_vehicle_id` with any additional vehicle fields.

The `Telematics` example prints usage with no arguments. To run one operation,
set `ROUTE4ME_API_KEY` for `register`, `register-vendor`, `list-v5` or `sync`, or
`ROUTE4ME_TELEMATICS_API_TOKEN` for the other modes. The `get`, `update` and
`delete`, `gateway-vehicles`, `gateway-locations` and `gateway-resync` modes also
require `ROUTE4ME_TELEMATICS_CONNECTION_TOKEN`.

The three `info-` commands use the telematics API token alone. The vehicle list
and track return arrays. The single-vehicle read returns an object.

```text
Telematics register MEMBER_ID
Telematics register-vendor MEMBER_ID true|false
Telematics list
Telematics list-v5 [PAGE PER_PAGE]
Telematics gateway-list
Telematics info-vehicles
Telematics info-vehicle VEHICLE_ID
Telematics info-track VEHICLE_ID
Telematics gateway-vehicles
Telematics gateway-locations
Telematics gateway-resync
Telematics get
Telematics create CREDENTIALS_JSON_FILE
Telematics update CREDENTIALS_JSON_FILE
Telematics delete
Telematics vendors-info
Telematics sync VEHICLE_JSON_FILE
```

Registration, creation, updates, deletion, synchronization and resync change account data.
The example reports a count, completion message or SDK error code so that connection
credentials stay out of its output. CI runs only its no-argument usage path; offline request tests use
synthetic tokens and never contact Route4Me or a telematics provider.

## OA member devices

These methods read devices, tracks, and stops with the constructor's API key.
Each call makes one GET request to `https://oa.route4me.com/api/v1/user/`.

| Method | Path | JSON result |
| --- | --- | --- |
| `get_oa_user_member_devices(filters)` | `members/devices` | Object with a `data` array |
| `get_oa_member_devices(member_id, filters)` | `members/{member_id}/devices` | Object with a `data` array |
| `get_oa_member_device(device_id, filters)` | `members/devices/{device_id}` | Object with a `data` array |
| `get_oa_member_device_track(device_id)` | `members/devices/{device_id}/track` | Array of track points |
| `get_oa_member_device_stop(device_id, stop_timestamp)` | `members/devices/{device_id}/stops/{stop_timestamp}` | Object with a `data` object |

The all-members and member-scoped lists accept an optional JSON object. Use `search` for a device alias or
external ID. An empty string omits the search filter. Use integer `offset` and
`limit` for pagination. Timestamp filters
use integer Unix seconds. The supported pairs are `created_time_from_ts` and
`created_time_trim_ts`, `last_moved_at_from_ts` and `last_moved_at_trim_ts`,
and `last_position_received_from_ts` and `last_position_received_trim_ts`.
The all-members list also accepts an integer `member_id` filter. The scoped
list takes its member ID as a signed 64-bit argument. A track lookup takes a
nonempty string device ID. Read the full result with `get_json_resp()`.
[All-member filters](https://github.com/route4me/route4me-json-schemas/blob/af8c169776ecf14fd9d565ba0ea411dcdae358a3/oa/User_members_devices.json),
[member filters](https://github.com/route4me/route4me-json-schemas/blob/af8c169776ecf14fd9d565ba0ea411dcdae358a3/oa/User_member_devices.json),
[track request](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Devices/User_member_device_track.sh).

For a single device, the optional filter object accepts `offset` and the six
timestamp bounds above. Its `data` field is an array even when the request
identifies one device. A stop lookup takes two nonempty strings. Pass the stop
timestamp as received so its text survives URL encoding. The response remains
available through `get_json_resp()`.
[Device filters](https://github.com/route4me/route4me-json-schemas/blob/af8c169776ecf14fd9d565ba0ea411dcdae358a3/oa/User_member_device.json),
[device reply](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Devices/User_member_device_RESPONSE.json),
[stop request](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Devices/User_member_device_stop.sh).

Set `ROUTE4ME_API_KEY` and use one of the following commands. The example
prints a count for device and track reads or a confirmation for a stop.

```text
OAMemberDevices list [FILTERS.json]
OAMemberDevices member MEMBER_ID [FILTERS.json]
OAMemberDevices device DEVICE_ID [FILTERS.json]
OAMemberDevices track DEVICE_ID
OAMemberDevices stop DEVICE_ID STOP_TIMESTAMP
```

## Vendor catalogs

The vendor catalog methods use `https://telematics.route4me.com/api/vendors.php`:
`get_telematics_vendors()`, `get_telematics_vendor(id)`,
`search_telematics_vendors(filters)` and `compare_telematics_vendors("1,2")`.
`get_oa_vendors()` uses the separate `https://oa.route4me.com/api/v1/vendors`
endpoint. Results remain available as server JSON through `get_json_resp()`.

Search accepts a JSON object with string fields `s` (text or keyword), `country`,
`size` and `feature`, optional `is_integrated` as bool or integer `0`/`1`, and
nonnegative integer `page` and `per_page`. Filters are combined without changing
the caller's object or inserting pagination defaults. Other non-null scalar
query fields are forwarded; empty strings are omitted. The constructor's API key
is used for every request.

The `Vendors` example reads `ROUTE4ME_API_KEY` from the environment and executes
one selected operation. It is built with the examples and is not a CTest test:

```text
Vendors list
Vendors get VENDOR_ID
Vendors search FILTERS_JSON_FILE
Vendors compare ID1,ID2
Vendors oa-list
Vendors oa-user-list
Vendors oa-user-active
Vendors oa-user-get VENDOR_USER_ID
```

For example, a search file can contain:

```json
{"s":"Fleet","country":"GB","size":"global","feature":"vehicle_tracking","is_integrated":1,"page":1,"per_page":15}
```

## OA user directories

These methods send GET requests to `https://oa.route4me.com/api/v1/user/`
with the constructor's API key in the query. Administrators can read the admin
and affiliate directories and list inactive participants. Administrators and
affiliates can read the vendor directory and list plain participants. Directory
reads suppress libcurl's verbose output for the duration of the request.

| Method | Path after `/api/v1/user/` | Example command |
| --- | --- | --- |
| `get_oa_user_admins()` | `admins` | `OAUserDirectories admins` |
| `get_oa_active_user_admins()` | `admins/active` | `OAUserDirectories active-admins` |
| `get_oa_user_admin(id)` | `admins/{id}` | `OAUserDirectories admin ID` |
| `get_oa_user_affiliates(limit = -1)` | `affiliates` | `OAUserDirectories affiliates [LIMIT]` |
| `get_oa_active_user_affiliates()` | `affiliates/active` | `OAUserDirectories active-affiliates` |
| `get_oa_user_affiliate(id)` | `affiliates/{id}` | `OAUserDirectories affiliate ID` |
| `get_oa_plain_participants(offset = -1, limit = -1)` | `participants/plain` | `OAUserDirectories participants [OFFSET [LIMIT]]` |
| `get_oa_inactive_participants()` | `participants/non-active` | `OAUserDirectories inactive-participants` |
| `get_oa_participant(id)` | `participants/{id}` | `OAUserDirectories participant ID` |
| `get_oa_user_vendors()` | `vendors` | `Vendors oa-user-list` |
| `get_oa_active_user_vendors()` | `vendors/active` | `Vendors oa-user-active` |
| `get_oa_user_vendor(id)` | `vendors/{id}` | `Vendors oa-user-get VENDOR_USER_ID` |

Item IDs are nonempty strings encoded as one path component. For
`get_oa_user_vendor(id)`, supply the OA vendor user's directory ID.

Each list call reads one page. Pagination arguments accept nonnegative signed
64-bit integers. The default `-1` omits that query field. For example,
`OAUserDirectories participants -1 25` supplies only a limit.

The paths and query authentication follow the official examples.
[administrator list](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Windows/Route4Me%20OA/User/User_admins_list.bat),
[active administrators](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Windows/Route4Me%20OA/User/User_active_admins.bat),
[administrator item](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Windows/Route4Me%20OA/User/User_admin_info.bat),
[affiliate list without pagination](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Windows/Route4Me%20OA/User/User_all_affiliates.bat),
[affiliate list with limit](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Affiliates/User_all_affiliates.sh),
[active affiliates](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Affiliates/User_active_affiliates.sh),
[affiliate item](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Affiliates/User_affiliate_info.sh),
[plain participants](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Participants/User_participants_list.sh),
[inactive participants](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Participants/User_non_active_participants.sh),
[participant item](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Participants/User_participant_get.sh),
[vendor-user list](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Vendors/User_vendors_list.sh),
[active vendor users](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Vendors/User_telematics_vendors_active.sh),
and [vendor-user item](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Vendors/User_telematics_vendor_get.sh).

Read the complete JSON reply with `get_json_resp()`. Directory lists contain a
`data` array, single-user reads contain a `data` object, and plain participant
lists can include `metadata.recordsTotal`. Unknown fields and null values are
retained, including the nullable vendor fields in the
[saved vendor reply](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Vendors/User_telematics_vendor_get_RESPONSE.json).

Set `ROUTE4ME_API_KEY` before selecting a command. `OAUserDirectories` and the
three `Vendors oa-user-*` commands print a count for lists or a confirmation
for an individual user. Run `OAUserDirectories` without arguments for usage.

## Address book v4 operations

`add_address_book_contacts(contact)` sends the contact object in the body of
a POST to `/api.v4/address_book.php`. To include the contact owner's member
ID, supply `member_id` as an integer in the contact:

```cpp
Json::Value contact(Json::objectValue);
contact["address_1"] = "10 Main St";
contact["cached_lat"] = 38.0;
contact["cached_lng"] = -77.0;
contact["member_id"] = Json::Int64(12345);
int result = sdk.add_address_book_contacts(contact);
```

To send the same positive integer `member_id` in both the query and the
contact body, pass the contact above to
`sdk.create_address_book_contact_for_member_v4(contact)`. The service checks
the caller's permissions. The command-line example reads the contact object
from a file.

```bash
./build/test/AddressBookOperations create-for-member CONTACT.json
```

`search_address_book_contacts(filters)` accepts a JSON object with optional
`query`, `fields` (comma-separated) and `display` strings, plus nonnegative
integer `offset` and `limit`. Use `display` values `routed` or `unrouted` to
select those contacts. Omit `query` to list a page of contacts. No pagination
defaults are added. Other non-null scalar options are forwarded, empty strings
are omitted, and the constructor supplies the API key. The filter object is
left unchanged.

`remove_address_book_contacts_by_ids(ids)` sends a DELETE request with the JSON
body `{"address_ids":[...]}`. Supply a nonempty array of integer or nonempty string
IDs; their types and values are preserved. Both new methods use
`https://www.route4me.com/api.v4/address_book.php`.

The existing lookup, update and single-ID deletion methods retain their query
parameters and behavior. `get_address_book_contacts_by_text(text)` and the
no-argument `get_address_book_contacts()` still use `limit=10` and `offset=0`.

Set `ROUTE4ME_API_KEY` and select one operation in the `AddressBookOperations`
example. Running it without arguments prints usage:

```text
AddressBookOperations get CONTACT_ID
AddressBookOperations update CONTACT_ID CONTACT_JSON_FILE
AddressBookOperations delete CONTACT_ID
AddressBookOperations delete-many IDS_JSON_FILE
AddressBookOperations search FILTERS_JSON_FILE
```

An update file can contain `{"address_alias":"Receiving desk"}`. A deletion
file contains only the ID array, for example `[12345,"67890"]`. A search file
can contain
`{"query":"Depot","fields":"address_id,address_alias","offset":20,"limit":10,"display":"unrouted"}`.
To list a page, use `{"offset":20,"limit":10}`.
Update and delete actions change stored contacts. The example is built by CI;
only request-capture tests run, without provider calls or credentials. These
operations demonstrate v4 behavior.

## Address book v5 operations

The following additive methods use
`https://wh.route4me.com/modules/api/v5.0/address-book/addresses` and the
constructor API key in the query string:

| Method | HTTP request |
| --- | --- |
| `get_address_book_contact_v5(id)` | GET `/show?address_id=...` |
| `search_address_book_contacts_v5(filters)` | GET `/index/all` with explicit `offset` and `limit` |
| `search_address_book_contacts_by_payload_v5(options)` | POST `/index/all` |
| `get_address_book_page_v5(options)` | GET `/index/pagination` |
| `get_address_book_page_by_payload_v5(options)` | POST `/index/pagination` |
| `get_address_book_clusters_v5(options)` | GET `/index/clustering` |
| `get_address_book_clusters_by_payload_v5(options)` | POST `/index/clustering` |
| `get_address_book_custom_fields_v5()` | GET `/custom-fields` |
| `get_address_book_contacts_by_ids_v5(ids)` | POST `/show` with `{"address_ids":[...]}` |
| `create_address_book_contacts_v5(contacts)` | POST `/batch-create` with `{"data":[...]}` |
| `create_address_book_contact_v5(contact)` | POST directly to the addresses collection with a single contact object |
| `update_address_book_contacts_by_ids_v5(ids, changes)` | PUT `/batch-update` with `address_ids` alongside the fields to update |
| `update_address_book_contacts_by_areas_v5(filter, changes)` | PUT `/update-by-areas` with `{"filter":{...},"data":{...}}` |
| `get_address_book_depots_v5()` | GET `/depots` |
| `get_address_book_job_status_v5(id)` | GET `/job-tracker/status/{id}` |
| `get_address_book_job_result_v5(id)` | GET `/job-tracker/result/{id}` |
| `update_address_book_contact_v5(id, data)` | PUT `/{id}` with the supplied JSON object |
| `remove_address_book_contacts_by_ids_v5(ids)` | DELETE `/delete` with `{"address_ids":[...]}` |
| `remove_address_book_contacts_by_areas_v5(filter)` | DELETE `/delete-by-areas` with `{"filter":{...}}` |
| `export_address_book_contacts_by_ids_v5(ids, filename)` | POST `/export` with `{"ids":[...],"filename":"..."}` |
| `export_address_book_contacts_by_area_ids_v5(territory_ids, filename)` | POST `/export-by-area-ids` with `{"territory_ids":[...],"filename":"..."}` |
| `export_address_book_contacts_by_areas_v5(filter)` | POST `/export-by-areas` with `{"filter":{...}}` |

Single IDs must be nonempty strings. Update IDs are encoded as one path
component. ID arrays must be nonempty and contain integers, including full-width
64-bit values. The methods preserve the caller's objects, arrays and nested
values. Search requires an explicit nonnegative integer `offset` and positive
integer `limit`; it makes one request without fetching more pages. Optional
`query`, `fields` and `display` values are strings. Other non-null scalar query
options are forwarded, numeric values retain their full width, and the
constructor API key overrides any supplied key. The search rejects HTTP errors,
empty responses and malformed or ambiguous JSON (including duplicate keys),
and returns the server JSON without a job
envelope. The area filter can contain `query`, `bounding_box` and `selected_areas`;
it is sent as supplied without filling in defaults or removing fields.

Each index call reads one response. For GET pagination, an empty object uses
the server defaults. Supply positive integers for `page` and `per_page`, and
a comma-separated string for `fields`. Cluster queries accept `query` and
`display`. The POST methods send the supplied JSON object as the request body,
including field arrays, nested filters, sort options or clustering settings.

Batch creation takes a nonempty array of contact objects. For updates by ID,
the first argument supplies the IDs even if the changes object also contains
`address_ids`. Both calls return the server JSON, including its `results`
array. An update by areas requires a nonempty filter object.

The area update, the v5 deletion and export methods, and both job reads expose a job response in `get_json_resp()`:
`{"status":202,"jobId":"...","location":"...","data":null}`. `status` is
the HTTP status; `jobId` and `location` come from `X-Job-Id` and `Location`
headers (empty strings if absent). `data` contains the server JSON, or null
for an empty HTTP 202 response. A 202 response to a submission means the job was
accepted. Pass the job ID to the status or result method to read the next state.
Each job read makes one GET request and encodes the ID as a single path segment.

A status read can return HTTP 200 while the job runs. Its `runningTime` field
contains the `X-R4M-Async-Job-Running-Time` header in seconds as a string, or
an empty string if absent. HTTP 303 exposes the result `location` and the
server's `data.status` (`processed` or `failed`) when a body is present.
The caller chooses when to request the result. A result read reports HTTP
errors through the SDK error code and preserves the raw response body.
The depot list returns the server's JSON directly.

Exports by address IDs require a nonempty integer array. Exports by territory
IDs require a nonempty array of nonempty strings; values such as `"00123"`
remain strings. Both take a nonempty filename. Area exports take a filter
object, including its optional `filename`, geographic selection and other
fields, without rewriting it. Arrays retain their order and duplicates.
These methods implement the JSON-body variants in the pinned
[Node resource](https://github.com/route4me/route4me-nodejs-sdk/blob/16eea06670dda25fd48e630a18daf045b59c3d93/src/resources/address-book-v5.js#L827),
[PHP resource](https://github.com/route4me/route4me-php-sdk/blob/cae844c1b64852447acc6c50fe08b0c09ab909b6/src/Route4Me/V5/AddressBook/AddressBook.php#L787)
and [.NET manager](https://github.com/route4me/route4me-net-core/blob/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/Managers/AddressBookContactsManagerV5.cs#L682).
The separate optional filename/extension query parameters described by the
OpenAPI schema are not exposed by these signatures.

The `AddressBookExports` example submits one request and prints the job
envelope. It does not poll, follow the response location or download a file.
Set `ROUTE4ME_API_KEY` and choose one action; no arguments only print usage:

```text
AddressBookExports ids IDS.json contacts.csv
AddressBookExports territories TERRITORY_IDS.json contacts.csv
AddressBookExports areas FILTER.json
```

For these export actions, `IDS.json` can contain `[12345,67890]`,
`TERRITORY_IDS.json` can contain `["area-one","area-two"]`, and `FILTER.json`
can contain:

```json
{"filename":"contacts.csv","selected_areas":[{"type":"circle","value":{"center":{"lat":38.024654,"lng":-77.338814},"distance":10000}}]}
```

Set `ROUTE4ME_API_KEY` and select an operation in the `AddressBookV5`
example. Running it without arguments prints usage:

```text
AddressBookV5 get CONTACT_ID
AddressBookV5 depots
AddressBookV5 job-status JOB_ID
AddressBookV5 job-result JOB_ID
AddressBookV5 get-many IDS_JSON_FILE
AddressBookV5 update CONTACT_ID CONTACT_JSON_FILE
AddressBookV5 create-many CONTACTS_JSON_FILE
AddressBookV5 create CONTACT_JSON_FILE
AddressBookV5 update-many IDS_JSON_FILE CHANGES_JSON_FILE
AddressBookV5 update-areas FILTER_JSON_FILE CHANGES_JSON_FILE
AddressBookV5 delete-many IDS_JSON_FILE
AddressBookV5 delete-areas FILTER_JSON_FILE
AddressBookV5 search FILTERS_JSON_FILE
AddressBookV5 search-body OPTIONS_JSON_FILE
AddressBookV5 page OPTIONS_JSON_FILE
AddressBookV5 page-body OPTIONS_JSON_FILE
AddressBookV5 clusters OPTIONS_JSON_FILE
AddressBookV5 clusters-body OPTIONS_JSON_FILE
AddressBookV5 custom-fields
AddressBookV5 delete-searched FILTERS_JSON_FILE
AddressBookV5 delete-chunked IDS_JSON_FILE
```

A contact file for batch creation contains an array such as
`[{"address_1":"10 Main St","lat":38.024654,"lng":-77.338814}]`.
For a large list of integer IDs, `delete-chunked` checks the entire input first
and submits up to 300 IDs per request in file order. It prints one JSON record
per accepted request with its zero-based offset, count and job receipt. An
empty list sends zero requests. On an error it stops immediately. Keep the
receipts and reconcile the failed batch before resuming, since a lost response
can follow server acceptance. Use the job ID to check a queued deletion.
An ID file can contain `[12345,67890]` and a changes file can contain
`{"address_alias":"Receiving desk"}`. An area filter file can contain:

```json
{"query":"Depot","bounding_box":null,"selected_areas":[{"type":"circle","value":{"center":{"lat":38.024654,"lng":-77.338814},"distance":10000}}]}
```

For example, a search file can contain
`{"query":"ToDelete","fields":"address_id,address_alias","offset":20,"limit":10}`.
Include `address_id` when selecting fields for deletion.
The explicit `delete-searched` action retrieves exactly that page, checks every
returned row for a positive, unique integer `address_id`, and submits one bulk
ID deletion only after the entire page passes validation. A missing/malformed
`results` array, invalid or duplicate IDs, or more results than the requested
limit stop the operation before deletion. Zero matches produce a message and
no deletion request. HTTP, JSON and transfer errors also stop the workflow;
deletion errors are reported without retrying. An accepted deletion still
uses the job response described above. The example does not fetch later pages
or use a separate delete-by-search endpoint.

Existing v4 lookup, search, update and deletion methods are unchanged. CI
builds the example, checks its no-argument usage path and runs offline
request/response fixtures without provider calls.

## OA login, logout and participant registration

`login_oa_user(email, password)` sends the login fields to
`POST https://oa.route4me.com/api/v1/user/login` without an API key.
Read the complete JSON reply with `get_json_resp()`. A successful reply
contains a `user` object and a `token` string. The caller can retain the
token for operations that accept an OA session token.
[OA login request](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Login%20and%20Logout/User_login.sh).

`logout_oa_user(session_cookie)` sends a bodyless GET to
`https://oa.route4me.com/api/v1/user/logout`. Supply an existing OA session's
Cookie header value, or omit the argument to send a request without a cookie.
The cookie applies to this request only. Redirects and verbose tracing are disabled.
An empty successful response leaves `get_json_resp()` null. A JSON reply remains
available through `get_json_resp()`. To run the example, set
`ROUTE4ME_OA_SESSION_COOKIE` for your session and run `OALoginRegistration logout`.

`register_oa_participant(fields)` sends the caller's JSON object to
`POST https://oa.route4me.com/api/v1/user/participants/register` with the
constructor API key in the query. The complete reply, including its `data`
object, is available through `get_json_resp()`.
[Participant registration request](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Participants/User_participant_register.sh).

Run `OALoginRegistration login` with `ROUTE4ME_OA_EMAIL` and
`ROUTE4ME_OA_PASSWORD` set, or `OALoginRegistration register-participant FIELDS.json`
with `ROUTE4ME_API_KEY` set. The example reports completion or a numeric SDK error.

## V4 member lookups

Use `get_user_v4(member_id)` for a single member record or
`get_users_page_v4(limit, offset)` to page through the member directory.
The existing `get_users()` reads the directory without pagination and
`get_subusers()` lists sub-users associated with the constructor key.
Read the service response with `get_json_resp()` after a successful call.

Set `ROUTE4ME_API_KEY` and run `MemberReads get MEMBER_ID`,
`MemberReads page 10 5` or `MemberReads subusers`. The example prints
the response size or member ID.

`get_drivers_v4()` reads the driver directory from `GET /api/drivers/view_drivers.php`
with the account key. The JSON array retains service order, identifiers and additional
fields. `MemberReads drivers` prints the number of returned drivers.

`validate_session(session_guid, member_id)` uses the session-validation endpoint
at `/datafeed/session/validate_session.php`. A successful request can return
`"authenticated": false`. Check the boolean before treating the session as valid.
With `ROUTE4ME_API_KEY` and `ROUTE4ME_SESSION_GUID` set, run
`MemberReads session MEMBER_ID` to print the authentication result.

## Account geofence settings

`update_account_geofence_settings(type, size, time_on_site)` sends the three
supplied strings as multipart fields named `geofence_type`, `geofence_size`
and `geofence_time_on_site` with the constructor API key. The service's
example uses `POST /actions/myAccount_settings_action.php`. A return value
of zero means the server returned HTTP 2xx. Use `get_raw_resp()` for the
exact reply, which may be empty. [Account settings request](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/UseCase/DynamicArrivalAndDepartureTimes/geofence_setting.bat)

To submit an update, set `ROUTE4ME_API_KEY` and run
`AccountGeofenceSettings set TYPE SIZE TIME_ON_SITE`. Run the example
without arguments to display usage.

## Account profile and preferred unit

`get_account_profile_v5()` reads `GET /modules/api/v5.0/profile-api` and returns
the profile object through `get_json_resp()`. `get_account_preferred_unit_v5(unit)`
reads the profile, then requests `/api.v4/user.php` with the profile's positive
integer `root_member_id` as the `member_id` query. On success it writes the
owner record's `preferred_units` string to `unit`. A failed lookup leaves the
output argument unchanged.

Set `ROUTE4ME_API_KEY` and run `AccountProfile profile` to print the member IDs
and profile unit, or `AccountProfile owner-unit` for the owner setting.

To expire a member session, set `ROUTE4ME_SESSION_GUID` and run
`AccountProfile expire-session USER_ID` with the account API key. The method
`expire_member_session(session_guid, user_id)` requests JSON from the legacy
session endpoint and preserves the service reply without assuming a success
envelope. The example prints only whether the request completed.
The example selects individual profile fields because the full response can
include an API key.

`get_member_capabilities_v4()` retrieves the current member's capability
object from `GET /api/member/capabilities.php`. Read its fields with
`get_json_resp()`, or run `AccountProfile capabilities` to list the names of
the capability groups returned for the constructor key.

`get_auth_history_config_v5()` reads the authentication history module's
configuration from `GET /modules/api/v5.0/auth-history/apiconf`. Use
`get_json_resp()` to access its `api_capabilities`, `api_preferences` and
any additional fields. `AccountProfile auth-history-config` lists the group names.

`get_member_configuration_settings_v5()` reads the settings for the current
member from `GET /modules/api/v5.0/member-configuration-settings`. Its
`data` array retains the configuration keys, values and visibility flags
returned by the service. `AccountProfile settings` prints the record count.

## OA administrator and affiliate writes

`create_oa_user_admin(fields)` sends a POST to `/api/v1/user/admins` on
`https://oa.route4me.com`. To update an account, use
`update_oa_user_admin(id, fields)` for `/api/v1/user/admins/{id}` or
`update_oa_user_affiliate(id, fields)` for `/api/v1/user/affiliates/{id}`.
Both send a PUT and encode the nonempty OA user ID as one path component.
All three send the supplied JSON object and authenticate with the constructor's
API key in the query. Read the full response, including its `data` object, with
`get_json_resp()`. [Administrator creation](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Windows/Route4Me%20OA/User/User_admin_create.bat),
[administrator update](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Windows/Route4Me%20OA/User/User_admin_update.bat),
[affiliate update](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Affiliates/User_affiliate_update.sh).

With `ROUTE4ME_API_KEY` set, select one command. The example reads the fields
from a JSON file and reports completion or a numeric SDK error.

```text
OAParticipantVendor admin create FIELDS.json
OAParticipantVendor admin update USER_ID FIELDS.json
OAParticipantVendor affiliate update USER_ID FIELDS.json
```

## OA participant and vendor writes

`create_oa_participant(fields)` and `create_oa_user_vendor(fields)` POST unchanged
JSON objects to `/api/v1/user/participants` and `/api/v1/user/vendors` on
`https://oa.route4me.com`. `update_oa_participant(id, fields)` and
`update_oa_user_vendor(id, fields)` PUT the unchanged object to `/{id}` using
an opaque OA user ID, distinct from integer `vendor_id` inside a vendor body.
All four use the constructor API key in the query, following the pinned participant
[create](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Participants/User_participant_create.sh)
and [update](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Participants/User_participant_update.sh)
and vendor [create](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Vendors/User_telematics_vendor_create.sh)
and [update](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Vendors/User_telematics_vendor_update.sh)
examples.

Set `ROUTE4ME_API_KEY` and select
`OAParticipantVendor {participant|vendor} create FIELDS.json` or
`OAParticipantVendor {participant|vendor} update USER_ID FIELDS.json`, choosing
one role and supplying a JSON object file. Output contains only completion or
a numeric SDK error, never IDs or response data. No arguments print usage only.

## OA participant connection writes

`create_oa_participant_telematics_connection(participant_id, fields)` sends the supplied JSON object.
`rename_oa_participant_telematics_connection(participant_id, connection_id, name)`
sends a JSON object containing only the string `name`, which may be empty.
`delete_oa_participant_telematics_connection(participant_id, connection_id)`
sends a DELETE without a body. All three use the constructor API key
in the query on `https://oa.route4me.com`. The pinned
[create request](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Participants/User_participant_telematics_connection_create.sh)
uses `participant_user_id`, `name`, `vendor_id`, `validate_remote_credentials`,
`api_key` and `vehicle_position_refresh_rate` in its JSON object. The JSON
`api_key` is the provider credential, separate from the constructor key.
Create and rename return a JSON envelope with an object in `data`.
[Rename request](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Participants/User_participant_tc_update_name.sh).
The pinned [delete request](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Participants/User_participant_telematics_connection_delete.sh)
has a [saved success response](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Linux/Route4Me%20OA/Participants/User_participant_telematics_connection_delete_success__RESPONSE.json)
with `data: null`. Read the complete response with `get_json_resp()`.

Set `ROUTE4ME_API_KEY` and select
`OAParticipantConnectionWrites create PARTICIPANT_ID FIELDS.json`,
`OAParticipantConnectionWrites rename PARTICIPANT_ID CONNECTION_ID NAME` or
`OAParticipantConnectionWrites delete PARTICIPANT_ID CONNECTION_ID`.
IDs must be nonempty. Creation reads the JSON object from a file. Each command
makes one request and prints a completion message or a numeric SDK error.

## V4 member changes

`create_user_v4(member)` sends a JSON object to create a member.
`update_user_v4(member)` sends the caller's object with its `member_id`
in the body. `delete_user_v4(member_id)` sends that ID in a DELETE body
and checks the service's boolean `status`. Each operation sends one request.

Set `ROUTE4ME_API_KEY` and use `V4MemberWrite create member.json`,
`V4MemberWrite update changes.json` or `V4MemberWrite delete MEMBER_ID`.
These commands change real account membership when run with a live key.

## Driver reviews (v5)

These methods use `https://wh.route4me.com/modules/api/v5.0/driver-reviews`
with the constructor API key in the query and JSON request headers:

| Method | Request |
| --- | --- |
| `create_driver_review_v5(data)` | POST collection |
| `get_driver_review_v5(review_id)` | GET `/{review_id}` |
| `update_driver_review_v5(review_id, data)` | PATCH `/{review_id}` |
| `update_driver_review_put_v5(review_id, data)` | PUT `/{review_id}` |
| `get_driver_reviews_v5(options)` | GET collection, one page |
| `get_driver_review_settings_v5(tracking_number)` | GET `/settings/get?tracking_number=...` |
| `get_driver_review_settings_by_member_v5()` | GET `/settings/get-by-member` for the authenticated member |
| `upload_driver_review_settings_v5(data)` | POST `/settings/upload` |

Review IDs and tracking numbers must be nonempty; they are encoded by the SDK.
Create, PATCH, PUT and settings upload accept JSON objects unchanged. The
service validates their fields. Fractional ratings, nulls, nested data and
extension fields are preserved. JSON image/file fields are not interpreted as
local file paths, and these methods do not perform multipart uploads.

List options are copied without adding pagination defaults or fetching more
pages. `page` accepts zero or a positive integer, `per_page` a positive integer;
`start`, `end`, `comments`, `text` and `tracking_number` are strings. The .NET
scalar filters `rating` and `member_id` accept integers. The OpenAPI integer
arrays `rating` and `member_ids` are sent with repeated query names, retaining
order and duplicates; empty arrays contribute no filter. Other options must be
non-null scalars. Full-width integers and query names/values are encoded, and
the constructor key takes precedence over an `api_key` option.

The [official cURL scripts and saved replies](https://github.com/route4me/route4me-curl/tree/c96af7da7f3fbd11b71b84e172c10e32401d619c/API_5/Linux/DriverRating),
[OpenAPI contract](https://github.com/route4me/route4me-json-schemas/blob/af8c169776ecf14fd9d565ba0ea411dcdae358a3/API5/driver-reviews.json)
and [.NET manager](https://github.com/route4me/route4me-net-core/blob/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/Managers/DriveReviewManagerV5.cs)
support these operations. Both PUT and PATCH are documented update variants.
The cURL single-review replies are bare objects while the newer .NET model
uses a `data` envelope; the SDK preserves either complete object without
rewrapping it. Lists retain `data`, `simple_pagination`, rating totals and
unknown metadata. Tracking-number settings have a `data` object; authenticated
member settings are a bare object. The saved settings-upload replies document
failures, not a success shape, so the SDK retains its complete object response
without assuming a particular success envelope.

HTTP errors, empty replies, malformed/ambiguous JSON, explicit `status:false`,
API `errors` and incorrect documented response shapes return existing SDK error
codes. Raw response bodies remain available. No retries, paging, file reads or
follow-up calls are added to the SDK methods.

Set `ROUTE4ME_API_KEY`, then run the explicit-action example:

```text
DriverReviewsV5 create review.json
DriverReviewsV5 get REVIEW_ID
DriverReviewsV5 patch REVIEW_ID review.json
DriverReviewsV5 put REVIEW_ID review.json
DriverReviewsV5 list filters.json
DriverReviewsV5 settings TRACKING_NUMBER
DriverReviewsV5 member-settings
DriverReviewsV5 upload-settings settings.json
```

A synthetic review body is
`{"tracking_number":"EXAMPLE","review":"Example review","rating":3.8}`;
list filters can be `{"page":0,"per_page":20,"rating":[1,3],"start":"2020-01-01"}`;
settings can be `{"question":"Example question?","logo_background_color":"#000000"}`.
The example prints usage without arguments. Hosted CI builds it and exercises
offline requests, response errors and client reuse with synthetic values.

## Location and customer lists (v5)

Four customer methods use `https://wh.route4me.com/modules/api/v5.0/customers`
with constructor API-key query authentication:

- `create_customer_v5(data)` sends POST to the collection.
- `get_customer_v5(customer_id)` sends GET to the encoded item path.
- `update_customer_v5(customer_id, data)` sends PUT to the encoded item path.
- `delete_customer_v5(customer_id)` sends DELETE to the encoded item path.

Create and update accept JSON objects and preserve them unchanged, including
contacts, addresses, contracts, facility IDs, nulls and extension fields. The
service validates field requirements. Supply nonempty IDs and a nonempty
constructor key. The [official cURL examples](https://github.com/route4me/route4me-curl/tree/643121fcc1fec191296281da8d972f9c5e432346/API_5/Linux/Customers)
and [.NET manager](https://github.com/route4me/route4me-net-core/blob/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/Managers/CustomerManagerV5.cs)
establish these paths and verbs. Update and deletion are item operations; no
collection PUT or DELETE is inferred from older labels.

Create/read/update retain the complete customer JSON object and raw body. A
customer's numeric `status` field is preserved as record data. The
[DELETE contract](https://integrate.route4me.com/reference/delete-customer)
specifies HTTP 204 No Content: deletion succeeds only on 204 with an empty body,
leaving `get_raw_resp()` empty and `get_json_resp()` null. Other statuses fail,
and a nonempty 204 body is rejected. This behavior is scoped to the new deletion
method; existing JSON requests still reject empty responses. HTTP/JSON/API
errors and unexpected customer response shapes use existing SDK error codes.

Set `ROUTE4ME_API_KEY`, then run `CustomersV5 create BODY.json`,
`CustomersV5 get CUSTOMER_ID`, `CustomersV5 update CUSTOMER_ID BODY.json`, or
`CustomersV5 delete CUSTOMER_ID`. A synthetic create/update body is
`{"name":"Example customer","external_id":"customer-001","status":0}`.
The example reports only success or an error code. No arguments print usage;
hosted CI exercises that usage plus offline synthetic request/error/reuse tests.
The existing list operations below retain their request and response behavior.

`get_locations_list_v5(options)` sends POST to
`https://wh.route4me.com/modules/api/v5.0/address-book/locations/list`.
`get_customers_list_v5(options)` sends POST to
`https://wh.route4me.com/modules/api/v5.0/customers/list`. These separate resources
use the constructor's API key in the query and JSON request headers, matching
the official cURL examples. Existing v4 address-book methods retain their behavior.

Both methods require a JSON object and send it unchanged, including nested
filters and extension fields. No pagination defaults are inserted and no further
pages are fetched. Field validation is left to the service. Locations can specify
`filters`, `selected_areas`, `page`, `per_page`, `group_by`, `selected_fields` and
`order_by` pairs such as `[["address_alias","asc"]]`. The customer model uses
`filters`, `page`, `per_page`, string-array `fields` and string-array `order_by`.

The returned JSON is preserved in `get_json_resp()` and `get_raw_resp()`, including
`items`, location `total_items_count` and any additional metadata. HTTP failures,
empty responses, malformed or ambiguous JSON and API `errors` return SDK errors.
These are list reads and do not use the asynchronous job-response envelope.

Set `ROUTE4ME_API_KEY` and supply an object file, for example
`{"filters":{"search_query":""},"page":1,"per_page":10}` for locations or
`{"page":1,"per_page":10}` for customers:

```text
LocationCustomerLists locations REQUEST.json
LocationCustomerLists customers REQUEST.json
```

Running without arguments only prints usage. Hosted CI builds the example and
runs offline request/response regressions using synthetic credentials.

## Location data, clustering and exports (v5)

These methods send one unchanged JSON object with POST and the constructor API
key in the query to `https://wh.route4me.com/modules/api/v5.0/address-book/locations/`:

| Method | Endpoint suffix | Response |
| --- | --- | --- |
| `get_locations_combined_v5(options)` | `list/combined` | Object containing location data and display configuration |
| `get_locations_clustering_v5(options)` | `clustering` | Object containing clusters and individual locations |
| `get_locations_heatmap_v5(options)` | `heatmap` | Object containing heatmap data and field names |
| `get_locations_territories_v5(options)` | `territories` | Object containing territories, counts and pagination |
| `get_locations_export_columns_v5(options)` | `export/columns` | Array of export-column metadata |

The [official cURL scripts and JSON files](https://github.com/route4me/route4me-curl/tree/643121fcc1fec191296281da8d972f9c5e432346/API_5/Linux/Locations)
confirm the production paths, query-key authentication and POST bodies. The
[.NET manager](https://github.com/route4me/route4me-net-core/blob/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/Managers/LocationManagerV5.cs)
and [response models](https://github.com/route4me/route4me-net-core/tree/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/DataTypes/V5/Locations)
establish the object/array response forms. The matching methods on the
[older facade](https://github.com/route4me/route4me-net-core/blob/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/Route4MeManagerV5.cs#L2611-L2724)
delegate to these POST methods; they do not establish separate GET operations.

Supply `filters`, `order_by`, `page`, `per_page`, `group_by` and
`selected_fields` as needed. Clustering can include `clustering.zoom` and
`with_clusters`; heatmap uses `zoom`; territory reads support
`territories_page`, `territories_per_page`, `territories_search_query` and
`territories_order_by`; export-column reads can include `address_ids` and
`excluded_ids`. The SDK requires an object and leaves field/range validation to
the service. It preserves nested filters, nulls, arrays and extensions without
adding defaults, requesting further pages or changing coordinates.

Complete responses remain available through `get_json_resp()` and
`get_raw_resp()`. Only the documented root object/array form is required; optional
model fields are not synthesized. HTTP failures, empty bodies, malformed or
ambiguous JSON and API `errors` return SDK errors.

To submit an export, call `export_locations_v5(options)`. It sends one POST to
`locations/export` with the supplied JSON object, including any format, filename,
columns and filters. Read `status`, `jobId`, `location` and `data` through
`get_json_resp()`. The SDK copies the final response's `X-Job-Id` and `Location`
header values when present. A 202 response may have an empty body. The service
generates the export in the background. [Production request](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/API_5/Linux/Locations/export_locations.sh) · [Export example](https://github.com/route4me/route4me-net-core/blob/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKTest/Examples/API5/Locations/ExportLocations.cs#L76-L92)

Set `ROUTE4ME_API_KEY` and supply an object file, for example
`{"filters":{"search_query":""},"page":1,"per_page":10}`:

```text
LocationReads combined REQUEST.json
LocationReads clusters REQUEST.json
LocationReads heatmap REQUEST.json
LocationReads territories REQUEST.json
LocationReads export-columns REQUEST.json
LocationReads start-export EXPORT_REQUEST.json
```

No arguments prints usage only. Hosted CI builds the example and runs synthetic,
offline request/response tests, including failure recovery and reuse with legacy
and asynchronous methods. Existing location-list and facility methods retain
their behavior.

## Depot territory page (apps endpoint)

`get_depot_territory(page)` sends one GET to
`https://apps.route4me.com/depots/territory/api/v1.0/territory/` with the
constructor API key and the supplied signed 64-bit `page` in the query. It retains
the trailing slash, sends no body or JSON-specific headers, and does not follow
links or fetch additional pages. This is the literal request in the
[official depot territory example](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Windows/Depot%20API/get_territory.bat#L2-L11).
The example uses page 1 and does not publish a server-side minimum or maximum.
The wrapper forwards zero and negative values too, leaving range validation to
the service.

That example has no saved response or published response schema. The method
therefore preserves the complete response bytes, including empty bodies and
embedded NULs, in `get_raw_resp()`. `get_json_resp()` remains null. A zero return
code means a successful HTTP 2xx transfer, not a decoded application status;
callers must interpret the returned content. HTTP failures retain the response
bytes and return `ERR_HTTP`; transfer/setup failures return curl-related SDK
errors. Existing JSON and raw-response methods keep their own behavior.

The separate `create_depot_territory(vendors, stores)` method submits one multipart
POST to `https://route4me.com/depot.php/territory/api/v1.0/territory/` with
the API key in the query. Supply the vendors text as published. An optional
pointer to stores text sends that field verbatim, including an empty value.
Omitting the pointer reproduces the vendors-only example. The server validates
the submitted fields. [Published territory creation request](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/Windows/Depot%20API/territory_create.bat)

`get_raw_resp()` contains the original body bytes. The actual HTTP status
and final response header block are in `get_json_resp()["status"]` and
`get_json_resp()["headers"]`. The method accepts HTTP 2xx and returns
`ERR_HTTP` for other status codes. To run the example, use
`DepotTerritory create VENDORS_TEXT [STORES_TEXT]`.

Set `ROUTE4ME_API_KEY`, then explicitly run `DepotTerritory get 1`. The example
checks that the page is a signed 64-bit integer before making a request and
writes the raw response to stdout.
No arguments print usage only. The offline fixture uses synthetic bytes to verify
the exact request, full-width pagination, response preservation, failures and
reuse; those synthetic bytes are not a claimed provider response format.

## Order custom field definitions (v4)

`get_order_custom_user_fields()`, `create_order_custom_user_field(data)`,
`update_order_custom_user_field(data)` and `delete_order_custom_user_field(id)`
use `https://api.route4me.com/api.v4/order_custom_user_fields.php` with the
constructor's API key in the query. They send GET, POST, PUT and DELETE,
respectively. The list request has no body or pagination defaults. Create and
update accept JSON objects and preserve their contents, including nested type
information, arrays, nulls and extension fields. Update data should include
`order_custom_field_id`. Delete accepts a positive signed 64-bit ID and sends
`{"order_custom_field_id":id}` as its JSON body.

Responses are available through `get_json_resp()` and `get_raw_resp()`. These
methods report HTTP failures and malformed JSON through the SDK's error codes.
They manage v4 field definitions. The separate v5 operations are described below.

Build the examples, set `ROUTE4ME_API_KEY` in the environment, and select one
action. Create, update and delete change the account's field definitions.

```text
./build/test/OrderCustomFields list
./build/test/OrderCustomFields create field.json
./build/test/OrderCustomFields update changes.json
./build/test/OrderCustomFields delete 12345
```

For example, `field.json` can contain:

```json
{"order_custom_field_name":"delivery_option","order_custom_field_label":"Delivery option","order_custom_field_type":"dropdown","order_custom_field_type_info":{"short_label":"Option","allowed_values":["standard","priority"]}}
```

To change a label, `changes.json` can contain
`{"order_custom_field_id":12345,"order_custom_field_label":"Service option"}`.
The example validates JSON input and requires a positive integer
`order_custom_field_id` for updates before making a request. It executes exactly
one selected action. With no arguments it only prints usage. Hosted CI builds
the example and runs deterministic request regressions with synthetic responses
and credentials; it does not contact the service.

## Orders and custom field definitions (v5)

These additive methods use `https://wh.route4me.com/modules/api/v5.0` and the
constructor's API key in the query. All return the received JSON through
`get_json_resp()` and `get_raw_resp()`, and report HTTP, API and strict JSON
parsing failures through the existing error codes. Empty responses are errors.

| Method | Request beneath the v5 base URL |
| --- | --- |
| `get_archived_orders_v5(data)` | `POST /orders/archive` |
| `search_orders_platform(data)` | `POST /orders-platform` |
| `get_order_groups_v5(data)` | `POST /orders/aggregation/combined` |
| `assign_optimization_profile_to_order_group_v5(profile_id, group_id)` | `POST /orders/aggregation/assign-optimization-profile` |
| `get_order_history_v5(options)` or `get_order_history_v5()` | `GET /orders/history` |
| `get_order_platform_custom_fields()` | `GET /orders-platform/order-custom-user-fields` |
| `create_order_platform_custom_field(data)` | `POST /orders-platform/order-custom-user-fields` |
| `update_order_platform_custom_field(uuid, data)` | `PUT /orders-platform/order-custom-user-fields/{uuid}` |
| `delete_order_platform_custom_field(uuid)` | `DELETE /orders-platform/order-custom-user-fields/{uuid}` |
| `get_order_custom_fields_v5()` | `GET /order-custom-user-fields` |

Archive **retrieves** archived orders; it does not move orders into an archive.
Supply an object such as `{"cursor":"","per_page":10,"filters":{}}` and use the
returned cursor explicitly for another page. Platform search accepts an object
such as `{"limit":10,"offset":0,"fields":["order_uuid"],"filters":{"display":"unrouted"}}`.
Both send the object unchanged, including nested filters, nulls, extensions,
duplicate array elements and full-width integers. Neither automatically follows
pages, and no pagination defaults are inserted. Platform search follows the
official PHP/.NET SDK contract; it does not implement or assume equivalence with
the separately documented `/orders/search` resource.

Order groups use the official Python SDK's aggregation resource. Pass a JSON
object such as `{"filters":{"scheduled_for_range":["2026-12-03","2026-12-04"],"statuses":[]}}`.
The list request preserves the body and response, including `data.items`.
To assign a profile to a group, pass its profile ID followed by the group ID
to `assign_optimization_profile_to_order_group_v5`. It sends both strings in
one JSON body. Read `get_raw_resp()` to inspect the service reply, which the
Python binding also permits as unparsed content.

History accepts optional integer `order_id` and string `tracking_number`, for
example `{"order_id":12345,"tracking_number":"tracking-reference"}`. Other
non-null scalar query options are forwarded with URL encoding; arrays and
objects are rejected. The constructor key takes precedence over an `api_key`
option. Empty string options are omitted. Numeric values retain their width.

Platform field create/update accept unchanged JSON objects. A create body can
contain `order_custom_field_name`, `order_custom_field_type`,
`order_custom_field_label` and the nested `order_custom_field_type_info` object.
For update, pass the returned field UUID separately and a body such as
`{"order_custom_field_label":"Receiving instructions"}`. Update and delete
require a nonempty string UUID, encoded as one path segment. Delete has no body.
These are distinct from v4 numeric IDs and from the separate v5 field-list
resource; the methods do not rewrite one resource into another.

Build the examples and set `ROUTE4ME_API_KEY` in the environment. Select exactly
one action; the three field mutation actions change account definitions:

```text
./build/test/OrdersV5 archive archive.json
./build/test/OrdersV5 search-platform search.json
./build/test/OrdersV5 groups groups.json
./build/test/OrdersV5 assign-profile PROFILE_ID GROUP_ID
./build/test/OrdersV5 history history.json
./build/test/OrdersV5 platform-fields
./build/test/OrdersV5 fields
./build/test/OrdersV5 create-field field.json
./build/test/OrdersV5 update-field FIELD_UUID changes.json
./build/test/OrdersV5 delete-field FIELD_UUID
```

The example rejects ambiguous or non-object JSON inputs before requests. With
no arguments it only prints usage. Hosted CI builds this example and runs the
request regressions using the shared simulated transport, synthetic credentials
and responses, without contacting the provider.

## Filter orders and read changes (v4)

`filter_orders(data)` and `filter_orders(data, options)` send POST
`https://api.route4me.com/api.v4/order.php`. Supply a JSON body with an
object-valued `filter` member, for example:

```json
{"filter":{"display":"unrouted","scheduled_for_YYMMDD":["2026-12-03","2026-12-04"],"tracking_numbers":["tracking-reference"]}}
```

The body is preserved, including nested `terms`, status arrays, nulls and
extension fields. A missing or non-object `filter` is rejected before sending
the POST; these methods retrieve orders and do not create them. Pass pagination
separately as `{"limit":10,"offset":0}`. `limit` and `offset` must be nonnegative
integers; no defaults are inserted and no next page is requested automatically.
The documented `limit:0` asks the service for all records, so select a positive
limit when you want a bounded page.

`get_order_updates(options)` sends GET
`https://api.route4me.com/api.v4/orders/changes.php`, with an optional integer
Unix-seconds `last_known_ts` query parameter, for example
`{"last_known_ts":1796256000}`. `get_order_updates()` sends no filter options.
The endpoint follows the official .NET constant, not the catalog's old
`/api.v4/order_updates.php` label. The method makes one request without polling
or modifying the caller's timestamp.

Both operations add the constructor's API key to the query, overriding an
`api_key` option. Other non-null scalar options are forwarded with URL encoding;
empty strings are omitted and arrays/objects are rejected. Full-width integers
are preserved. Read the complete response through `get_json_resp()` or
`get_raw_resp()`; HTTP failures, empty responses and malformed or ambiguous JSON
are errors. Existing order creation, update and read methods retain their
original behavior.

Build the examples, set `ROUTE4ME_API_KEY` in the environment and choose one read:

```text
./build/test/OrderFiltering filter filter.json pagination.json
./build/test/OrderFiltering changes changes.json
```

The example strictly parses the input objects before sending requests. With no
arguments it only prints usage. Hosted CI builds the example and runs shared
simulated-transport regressions covering both operations, input preservation,
query encoding, failures, client reuse and legacy behavior, without provider calls.

## Address barcodes

`get_address_barcodes(filters)` and `save_address_barcodes(data)` use
`https://wh.route4me.com/modules/api/v5.0/address-barcodes` with the constructor's
API key in the query. Both accept JSON objects and preserve the caller's data.

For retrieval, supply a string `route_id`, integer `route_destination_id`, and
nonnegative integer `limit`. An optional string `cursor` selects the next page;
null or empty cursors are omitted. No defaults are inserted. Other non-null
scalar query options are forwarded. Read the response through `get_json_resp()`;
the server's `next_page_cursor` can be supplied as `cursor` for the next call.

For saving, supply `route_id`, `route_destination_id` and a `barcodes` array.
Barcode objects can contain `barcode`, `lat`, `lng`, `timestamp_date`,
`timestamp_utc`, `scanned_at` and `scan_type`. The payload is sent unchanged,
including additional nested fields; the server validates the barcode data.

Set `ROUTE4ME_API_KEY` and choose one action in the build-only example:

```text
AddressBarcodes get FILTERS_JSON_FILE
AddressBarcodes save BARCODES_JSON_FILE
```

A retrieval file can contain
`{"route_id":"ROUTE_ID","route_destination_id":12345,"limit":10}`.
The save action stores scans. Running the example without arguments prints
usage. CI captures requests with dummy credentials and makes no provider calls.

## GPS history and user locations

`get_device_tracking_history_v5(vehicle_id)` implements the exact request in the
[official device history cURL example](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/API_5/Windows/TrackingHistory/get_device_tracking_history.bat):
GET `https://wh.route4me.com/modules/api/v5.0/gps` with constructor `api_key`,
`format=json` and the nonempty string `vehicle_id`, all URL encoded. No other
query fields or body are added. This is distinct from `/gps/tracking`, which has
different application, device and coordinate parameters, and from the tracking
history export below.

No response envelope or matching response fixture is published with that cURL
example. This method therefore retains any valid JSON value in `get_json_resp()`,
including arrays, objects, scalar values and JSON null, without inventing fields
or interpreting a `status` property. The exact response text remains available in
`get_raw_resp()`. HTTP failures, empty bodies, malformed/duplicate/trailing JSON
and the SDK's standard top-level API `errors` responses return an error. Other
methods retain their existing response contracts. There is no retry or polling.

Set `ROUTE4ME_API_KEY` and run `DeviceGPSHistory get VEHICLE_ID` to print the
returned JSON. No arguments print usage without a request. Hosted offline tests
verify the published request and generic JSON preservation using synthetic
responses; they do not verify production service behavior or a provider envelope.

`get_device_location_history(filters)` reads JSON from
`https://api.route4me.com/api/track/get_device_location.php`. Supply a nonempty
string `route_id`. Optional fields are integer `member_id`, `start_date` and
`end_date`, string `time_period`, and boolean `last_position`. Integer timestamps
keep their full width. The method selects `format=json`; an explicit different
format is rejected. Filters are left unchanged and the constructor's API key is
used in the query.

`get_device_location_history_raw(filters)` uses the same endpoint and accepts
`format` values `json`, `xml`, `csv` and `txt`. Omitted format and optional filters
stay omitted, allowing the service's default format. Read the exact response
bytes from `get_raw_resp()`; `get_json_resp()` is null. Empty successful responses
are accepted. HTTP and transport failures return an SDK error. Raw responses
are not inspected for JSON error fields; their content remains unchanged.

`get_user_locations()` and `search_user_locations(query)` read
`https://api.route4me.com/api/track/view_user_locations.php`. The search query is
a nonempty member ID, name or email string. These methods and JSON history
preserve the service's JSON structure in `get_json_resp()` and report HTTP,
malformed/empty JSON and API `errors` responses as SDK errors.

`get_user_locations_for_route(route_id, matches)` makes one account-wide GET to
`/api/track/view_user_locations.php` with only the constructor's `api_key` in
the query. It selects member records locally and keeps only tracking positions
whose `route_id` exactly matches the supplied nonempty ID. On success, the
caller owns an independent `matches` array, which is empty when no positions
match. The SDK keeps the full account response in `get_json_resp()` and
`get_raw_resp()`. The `route-users` example prints only the matches.
See the [official C SDK implementation](https://github.com/route4me/route4me-c-sdk/pull/285).

Set `ROUTE4ME_API_KEY` and select a read action:

```text
GPSTracking history FILTERS.json
GPSTracking raw FILTERS.json
GPSTracking export FILTERS.json OUTPUT_FILE
GPSTracking users
GPSTracking route-users ROUTE_ID
GPSTracking search-users "Driver name"
GPSTracking find-asset QUERY OUTPUT_FILE
```

`export_tracking_history_v5(filters)` reads the v5 tracking history file
with the supplied query fields. For example, use `{"member_id":42,"format":"csv"}`
to select a member and output format. The returned bytes are available in
`get_raw_resp()`. The `export` example writes them in binary mode after a
successful response.

A JSON history file can contain `{"route_id":"ROUTE_ID","time_period":"all_time"}`.
For a custom range, use
`{"route_id":"ROUTE_ID","time_period":"custom","start_date":1476910800,"end_date":1477515540}`.
An open-ended range can omit `end_date`. For raw CSV output, add `"format":"csv"`
and select `raw`. Named periods include `today`, `yesterday`, `thismonth`,
`7days`, `14days`, `30days`, `60days`, `90days` and `all_time`.

`find_asset_route_raw(query)` sends the supplied nonempty query and the constructor
API key to `GET /api/asset/find_route.php`. A zero return code means the service
returned HTTP 2xx. Read the exact response bytes with `get_raw_resp()`. The service
example saves them to a file. The `find-asset` command does the same, including for
an empty reply. [Asset route lookup example](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/UseCase/NotifyTrackingInfo/asset_tracking.bat)

## Vehicle records and pages

`create_vehicle_v5(data)` sends POST to
`https://wh.route4me.com/modules/api/v5.0/vehicles`. `get_vehicle_v5(id)`,
`update_vehicle_v5(id, data)` and `delete_vehicle_v5(id)` send GET, PATCH and
DELETE to `/{id}`. Create and update require a JSON object and send it unchanged;
the service validates the vehicle fields. IDs must be nonempty and are encoded
as one path component. The constructor's API key is used in the query.

`get_vehicles_paginated_v5()` reads `/paginate` without inserting defaults.
Its options overload accepts numeric `page` and `per_page`, `show` values
`active`, `all`, `pending` or `deleted`, and a string `search_query`.
Use `"order_by":[["vehicle_alias","asc"],["vehicle_type_id","desc"]]` for
indexed sorting fields. Other non-null scalar options are forwarded; nested
objects and arrays are rejected except for `order_by`. Options that collide
with generated `order_by` fields are rejected. Numeric query values
keep their full width, and input objects remain unchanged. Each call fetches
one page; the returned pagination metadata is preserved.

`get_vehicle_profile_by_license_plate(plate)` reads `/license` with the
nonempty string query field `vehicle_license_plate`. Its response retains the
vehicle/profile information supplied by the service.

All six operations expect JSON responses, including single-vehicle DELETE.
Read the response through `get_json_resp()` or `get_raw_resp()`. HTTP failures,
empty responses, malformed/ambiguous JSON and API `errors` return SDK errors.
They retain the existing legacy vehicle and asynchronous lifecycle interfaces.

Set `ROUTE4ME_API_KEY` and select an action:

```text
VehiclesV5 create DATA.json
VehiclesV5 get VEHICLE_ID
VehiclesV5 update VEHICLE_ID DATA.json
VehiclesV5 delete VEHICLE_ID
VehiclesV5 page [OPTIONS.json]
VehiclesV5 legacy-page [OPTIONS.json]
VehiclesV5 license "LICENSE PLATE"
```

Use `VehiclesV5 legacy-page` for the unversioned vehicle list at
`https://wh.route4me.com/modules/api/vehicles`. To select a page, put
`{"page":2,"perPage":10}` in the options file. The SDK method
`get_vehicles_paginated_legacy(options)` sends `with_pagination=true`, fetches
one page and retains the vehicle rows, pagination links and other response fields.

For an update, `DATA.json` can contain `{"vehicle_alias":"Depot van"}`.
An options file can contain
`{"page":2,"per_page":25,"show":"active","order_by":[["vehicle_alias","asc"]]}`.
Create, update and delete modify records. Running the example without arguments
only prints usage. Hosted CI builds it and runs offline request/response tests
without provider calls.

## Vehicle tracking and location search

`get_vehicle_track_v5(vehicle_id)` reads
`https://wh.route4me.com/modules/api/v5.0/vehicles/{id}/track` with GET. The
overload accepting a JSON options object forwards optional string `start` and
`end` dates. The nonempty vehicle ID is encoded as one path component, including
slashes and dot segments. Other non-null scalar query extensions are accepted;
arrays and objects are rejected. Empty strings are omitted and booleans use 1/0.
The caller's options remain unchanged.

`search_vehicles_v5(data)` sends an unchanged JSON object to
`https://wh.route4me.com/modules/api/v5.0/vehicles/search` with POST. The documented
body contains `vehicle_ids` (an array of strings), `lat` and `lng`. Field
validation belongs to the service. Both methods use JSON headers and the
constructor's API key in the query.

Read the original JSON through `get_json_resp()` or `get_raw_resp()`. Tracks
retain the `{ "data": [...] }` response and search retains its vehicle array,
including empty results. HTTP failures, empty responses, malformed or ambiguous
JSON and API `errors` return SDK errors. Neither method polls jobs or follows
response locations. Existing vehicle methods keep their behavior.

`get_latest_vehicle_locations_v5(vehicle_ids)` reads the latest reported
locations with `GET /modules/api/v5.0/vehicles/location`. Omit the vector to
request all visible vehicles, or pass one or more nonempty vehicle IDs. Each
ID is sent as a separate `ids[]` query parameter with the constructor API key.
The JSON response includes a `data` array with fields such as `vehicle_id`,
`activity_timestamp`, `lat` and `lng`. Use `get_json_resp()` to read the full
response. [Production vehicle locations request](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/API_5/Linux/Vehicles/get_vehicle_locations.sh).

Set `ROUTE4ME_API_KEY` and select an action:

```text
VehicleTracking track VEHICLE_ID [OPTIONS.json]
VehicleTracking search DATA.json
VehicleTracking locations [VEHICLE_ID ...]
```

An options file can contain `{"start":"2026-01-01","end":"2026-01-02"}`.
A search body can contain
`{"vehicle_ids":["VEHICLE_ID"],"lat":40.777213,"lng":-73.9669}`.
Running without arguments only prints usage. Hosted offline tests capture the
requests and supply synthetic responses without contacting a provider.

These contracts follow the [official vehicle OpenAPI](https://github.com/route4me/route4me-json-schemas/blob/af8c169776ecf14fd9d565ba0ea411dcdae358a3/API5/vehicles.json),
[Node track and search methods](https://github.com/route4me/route4me-nodejs-sdk/blob/16eea06670dda25fd48e630a18daf045b59c3d93/src/resources/vehicles-v5.js),
and production cURL [track](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/API_5/Linux/Vehicles/get_vehicle_track.sh)
and [search](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/API_5/Linux/Vehicles/search_vehicles.sh)
examples. No facility-array query encoding is inferred from the .NET model;
that optional variant lacks a working serialization contract in the cited source.

## Facilities

The facility methods use `https://wh.route4me.com/modules/api/v5.0/facilities`
with constructor API-key query authentication and JSON headers:

| Method | Request |
| --- | --- |
| `get_facilities_v5([options])` | GET collection, one page |
| `get_facility_v5(id)` | GET `/{id}` |
| `create_facility_v5(data)` | POST collection with JSON object |
| `update_facility_v5(id, data)` | PUT `/{id}` with JSON object |
| `delete_facility_v5(id)` | DELETE `/{id}`, expecting JSON |
| `get_facility_types_v5()` | GET `/types` |
| `get_facility_type_v5(type_id)` | GET `/types/{type_id}` |

Facility IDs are nonempty strings encoded as one path component; facility-type
IDs are positive 64-bit integers. Create/update preserve the caller's object,
including nested coordinates, facility-type assignments and nullable custom data.
The service validates field requirements. Responses retain their original JSON:
list pagination metadata, individual resources, the type collection's `data`, and
the remaining-facility array returned by deletion. No links are followed and no
job envelope is added. HTTP failures, empty responses, malformed or ambiguous
JSON and API `errors` return SDK errors.

List options support integer `page`, `per_page`, `status` and `facility_type_id`,
and string `search_query` and `filters`. Other non-null scalar extensions are
forwarded; numbers retain their width and are URL-encoded, booleans use 1/0,
and empty strings are omitted. The constructor key overrides an `api_key` option.
The documented object-valued `order_by` variant is deferred because its nested
query serialization is not established by the cited SDK/cURL examples. Objects
and arrays are rejected, and no pagination defaults are inserted.

Set `ROUTE4ME_API_KEY` and choose an explicit action:

```text
Facilities list [OPTIONS.json]
Facilities get FACILITY_ID
Facilities create DATA.json
Facilities update FACILITY_ID DATA.json
Facilities delete FACILITY_ID
Facilities types
Facilities type TYPE_ID
```

An options file can contain `{"page":1,"per_page":10,"search_query":"Depot"}`.
A create/update body can contain
`{"facility_alias":"Depot","address":"Example address","coordinates":{"lat":40.777213,"lng":-73.9669},"facility_types":[{"facility_type_id":1,"is_default":true}]}`.
Create, update and delete modify records. Without arguments the example only
prints usage. Hosted offline tests capture requests and provide synthetic
responses without contacting the service.

Contracts follow the official [create](https://integrate.route4me.com/reference/create-facility),
[list](https://integrate.route4me.com/reference/list-facilities),
[read](https://integrate.route4me.com/reference/get-facility), and
[delete](https://integrate.route4me.com/reference/delete-facility) documentation,
the pinned [.NET facility manager](https://github.com/route4me/route4me-net-core/blob/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/Managers/FacilityManagerV5.cs),
and production [cURL examples](https://github.com/route4me/route4me-curl/tree/643121fcc1fec191296281da8d972f9c5e432346/API_5/Linux/Facilities).

## Location types

The v5 location-type methods use
`https://wh.route4me.com/modules/api/v5.0/address-book/locations/types`, JSON
headers and the constructor's API key in the query:

| Method | Request |
| --- | --- |
| `get_location_types_v5()` | GET collection, without a body |
| `get_location_type_v5(id)` | GET `/{id}` |
| `create_location_type_v5(data)` | POST collection with JSON object |
| `update_location_type_v5(id, data)` | PUT `/{id}` with JSON object |
| `delete_location_type_v5(id)` | DELETE `/{id}`, expecting JSON |

The nonempty identifier is encoded as one path component. Create and update
preserve the supplied object, including `name`, nullable `description`, boolean
`is_parent_type` and `is_child_type`, and extension fields. The service validates
field requirements. Read the original response with `get_json_resp()` or
`get_raw_resp()`: listing retains `data`, `meta` and `links`, item calls retain
the resource, and deletion retains its `status` field. Deletion requires boolean
`status: true` for success; false returns an API error, while a missing or
non-boolean status returns a JSON error. HTTP failures, empty responses,
malformed or ambiguous JSON and API `errors` also return SDK errors.

The list method matches the no-filter C# and cURL calls. Optional GET-body
filtering and pagination documented by the service are not sent by this method;
it does not fetch additional pages or follow links. Existing location/customer
list methods and their POST body semantics remain unchanged.

Set `ROUTE4ME_API_KEY` and choose an explicit action:

```text
LocationTypes list
LocationTypes get LOCATION_TYPE_ID
LocationTypes create DATA.json
LocationTypes update LOCATION_TYPE_ID DATA.json
LocationTypes delete LOCATION_TYPE_ID
```

A create/update object can contain
`{"name":"Depot","description":null,"is_parent_type":true,"is_child_type":false}`.
Create, update and delete modify records. Without arguments the example only
prints usage. Hosted offline tests capture requests and supply synthetic
responses; they do not call the provider.

The paths and responses follow the official [list](https://integrate.route4me.com/reference/list-location-types),
[create](https://integrate.route4me.com/reference/create-location-type),
[read](https://integrate.route4me.com/reference/get-location-type),
[update](https://integrate.route4me.com/reference/update-location-type), and
[delete](https://integrate.route4me.com/reference/delete-location-type) contracts,
the pinned [.NET location-type methods](https://github.com/route4me/route4me-net-core/blob/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/Managers/LocationManagerV5.cs#L445-L779),
and production [cURL examples](https://github.com/route4me/route4me-curl/tree/643121fcc1fec191296281da8d972f9c5e432346/API_5/Linux/LocationTypes).

## Temporary vehicle assignment and execution

`assign_vehicle_v5(data)` sends POST to
`https://wh.route4me.com/modules/api/v5.0/vehicles/assign`.
`execute_vehicle_order_v5(data)` sends POST to `/vehicles/execute` on the same
production host. Both use the constructor's API key in the query, send JSON
headers and preserve the supplied JSON object without inserting defaults.
These calls change assignments or execute a vehicle order.

For assignment, the documented fields include `assigned_member_id`, `expires_at`
(Unix timestamp), a `vehicle_id` or `vehicle_license_plate`, and optional boolean
`force-assignment`. The schema uses integers for member and expiry values;
official cURL examples also send strings. The wrapper leaves values unchanged
and lets the service validate fields. Execution uses `vehicle_id`, `lat` and
`lng`, including signed coordinates.

Read the unmodified server response through `get_json_resp()` or `get_raw_resp()`.
Assignment returns its JSON array, while execution returns vehicle/order data.
These synchronous responses use no job envelope or automatic polling. HTTP
failures, empty responses, malformed/ambiguous JSON and API `errors` return SDK
errors. Existing vehicle and asynchronous lifecycle methods retain their behavior.

Set `ROUTE4ME_API_KEY` and explicitly select an action:

```text
VehicleAssignment assign DATA.json
VehicleAssignment execute DATA.json
```

For assignment, an object can contain
`{"vehicle_id":"VEHICLE_ID","assigned_member_id":1,"expires_at":1893456000,"force-assignment":false}`.
For execution, use the intended vehicle and location, for example
`{"vehicle_id":"VEHICLE_ID","lat":40.777213,"lng":-73.9669}`.
The example reads one JSON object from the supplied file; running without
arguments only prints usage. Hosted CI builds it and runs offline regression
fixtures with synthetic credentials and no provider calls.

## Vehicle lifecycle

The v5 lifecycle methods use `https://wh.route4me.com/modules/api/v5.0/vehicles`
with the constructor's API key in the query. Existing vehicle methods retain
their endpoints and behavior.

- `get_vehicles_by_state(state, search_query)` sends GET to the base endpoint
  with `show=active`, `all`, `pending` or `deleted` and an optional search string.
- `bulk_activate_vehicles(ids)`, `bulk_deactivate_vehicles(ids)`,
  `bulk_restore_vehicles(ids)` and `bulk_delete_vehicles(ids)` send POST to
  `/bulk/activate`, `/bulk/deactivate`, `/bulk/restore` and `/bulk/delete`.
  Supply a nonempty JSON array of nonempty string IDs. They are encoded as
  indexed query fields `vehicle_ids[0]`, `vehicle_ids[1]`, etc.; no body is sent.
- `bulk_update_vehicles(vehicles)` sends POST to `/bulk/update` with the JSON
  body `{"vehicles":[...]}`. Supply a nonempty array of objects, each containing
  a nonempty string `vehicle_id`. Additional fields, nested values, order and
  duplicates are preserved. All array arguments are left unchanged.
- `get_vehicle_job_status(job_id)` and `get_vehicle_job_result(job_id)` send
  GET to `/job-tracker/status/{job_id}` and `/job-tracker/result/{job_id}`.
  A nonempty job identifier is encoded as one path component.

State-list responses retain their JSON structure. Lifecycle submissions and
job reads expose `{"status":202,"jobId":"...","location":"...","data":...}`
through `get_json_resp()`: `status` is the HTTP status, `jobId` and `location`
come from response headers, and `data` retains the service's JSON response.
An empty accepted HTTP 202 body has null `data`; missing headers give empty
strings. Acceptance does not mean that the background job has completed.
Read `get_raw_resp()` for the unmodified response body. HTTP errors, malformed
JSON and API `errors` are reported through existing SDK errors. Empty 204
responses and 303 redirects are not treated as successful vehicle job replies.
These methods do not poll or follow a returned Location automatically.

Set `ROUTE4ME_API_KEY` and choose an explicit action in the example:

```text
VehicleLifecycle list active
VehicleLifecycle list deleted "Depot van"
VehicleLifecycle activate IDS.json
VehicleLifecycle deactivate IDS.json
VehicleLifecycle restore IDS.json
VehicleLifecycle delete IDS.json
VehicleLifecycle update VEHICLES.json
VehicleLifecycle job-status JOB_ID
VehicleLifecycle job-result JOB_ID
```

An ID file contains `["VEHICLE_ID_1","VEHICLE_ID_2"]`; an update file can contain
`[{"vehicle_id":"VEHICLE_ID_1","vehicle_alias":"Depot van"}]`. Lifecycle actions
modify only the explicitly listed vehicles. CI builds the example, checks its
no-argument usage and runs offline transport fixtures with dummy credentials.

### V5 team users

`add_driver_skills(user_id, skills)` reuses `update_team_user` to send one PATCH
to `https://wh.route4me.com/modules/api/v5.0/team/users/{user_id}`. Supply a
nonempty JSON array of strings, for example `["Forklift","First aid"]`. The
request body is `{"custom_data":{"driver_skills":"Forklift,First aid"}}`.
This follows the pinned [.NET helper](https://github.com/route4me/route4me-net-core/blob/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/Managers/TeamManagementManagerV5.cs#L447)
and production [cURL request](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/API_5/Linux/TeamManagement/add_driver_skills.sh).
It sends the supplied field without reading or appending existing skills. Order,
duplicates, whitespace and individual empty strings are preserved. Commas inside
strings remain literal commas; there is no additional delimiter escaping.
Non-string entries and an empty array are rejected before any request. Existing
`update_team_user` remains available for a caller-prepared custom-data object.
The service's full JSON and raw response remain accessible through the usual
response accessors, with the same strict errors as `update_team_user`.

Set `ROUTE4ME_API_KEY` and use `DriverSkills set USER_ID SKILLS.json` for this
explicit write. The example reports success or an error code without printing
team-user records. Hosted CI runs offline request fixtures and only the example's
no-argument usage; it does not send live API requests.

Five additive methods use `https://wh.route4me.com/modules/api/v5.0/team/users`
with the constructor API key in the query:

- `get_team_users()` sends GET to the collection, once, without pagination options.
- `create_team_user(data)` sends POST with an unchanged JSON object.
- `get_team_user(user_id)` sends GET to `/{user_id}`.
- `update_team_user(user_id, data)` sends PATCH to `/{user_id}` with an unchanged JSON object.
- `delete_team_user(user_id)` sends DELETE to `/{user_id}` without a body.

Supply the numeric user ID as a nonempty string. It is encoded as one path
component without narrowing; the service validates its value. Create and update
preserve fields such as `member_first_name`, `member_email`, `OWNER_MEMBER_ID`,
`READONLY_USER`, and nested extensions. The service validates field requirements
and permissions. Existing `get_users()`, `get_subusers()` and `modify_member()`
keep their original interfaces and request behavior.

Read the full JSON response with `get_json_resp()` and the unmodified body with
`get_raw_resp()`. The official schema describes an array of team users; response
objects are also preserved rather than flattened. HTTP errors, empty replies,
malformed or ambiguous JSON, and API `errors` use the SDK's existing error codes.

The [official schema](https://github.com/route4me/route4me-json-schemas/blob/af8c169776ecf14fd9d565ba0ea411dcdae358a3/API5/team-management.json),
[Node SDK](https://github.com/route4me/route4me-nodejs-sdk/blob/16eea06670dda25fd48e630a18daf045b59c3d93/src/resources/team-management.js)
and [cURL examples](https://github.com/route4me/route4me-curl/tree/643121fcc1fec191296281da8d972f9c5e432346/API_5/Linux/TeamManagement)
confirm these paths, verbs, JSON bodies and query authentication. Update and
delete require an ID path segment; they are not collection operations.

Set `ROUTE4ME_API_KEY`, then choose one explicit action:

```text
./build/test/TeamUsers list
./build/test/TeamUsers get USER_ID
./build/test/TeamUsers create BODY.json
./build/test/TeamUsers update USER_ID BODY.json
./build/test/TeamUsers delete USER_ID
```

Create, update and delete modify team users. Put the desired fields in a JSON
object file; for example, an update can contain `{"member_first_name":"Example"}`.
The example performs only the selected request and prints its success or error
code without echoing user records. Hosted CI builds it, checks no-argument usage
and runs deterministic request regressions with simulated transport and dummy
credentials. It makes no live account or permission changes during testing.

`bulk_create_team_users(users, conflicts)` sends one POST to
`https://wh.route4me.com/modules/api/v5.0/team/bulk-insert`. Supply a nonempty
JSON array of objects; the request body is `{"users":[...]}`. All user fields,
array order and duplicates are preserved. The optional `conflicts` argument
accepts `"fail"`, `"overwrite"` or `"skip"`. Omit it (or pass `nullptr`) to leave
the service default in effect. The constructor API key remains the only
authentication query value. The service validates each user's fields and
permissions.

The [Node bulk method](https://github.com/route4me/route4me-nodejs-sdk/blob/16eea06670dda25fd48e630a18daf045b59c3d93/src/resources/team-management.js#L212),
[official schema](https://github.com/route4me/route4me-json-schemas/blob/af8c169776ecf14fd9d565ba0ea411dcdae358a3/API5/team-management.json)
and [cURL bulk-create request](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/API_5/Windows/TeamManagement/bulk_create_members.bat)
establish `/team/bulk-insert`. The conflicting `/team/users/bulk-insert` path
in a newer example is not used by this method. The documented response is JSON
(HTTP 200); its full shape is retained through `get_json_resp()`. Empty replies,
including empty HTTP 202, are reported as errors; no asynchronous job response
is inferred. The method does not retry, split the users into batches or poll.

With `ROUTE4ME_API_KEY` set, run one explicit write:

```text
./build/test/BulkTeamUsers insert USERS.json
./build/test/BulkTeamUsers insert USERS.json skip
```

The file contains a JSON array of the desired user objects. This example prints
only request success or an SDK error code. Hosted CI builds it and runs its
no-argument usage check and simulated-transport regressions without live user
creation.

### Route breaks

`insert_route_breaks(data)` sends one POST to
`https://wh.route4me.com/modules/api/v5.0/route-breaks`. The six route-break
catalog entries share this operation: the four insertion variants select a
different `breaks[].type` in the same body. Supply a JSON object containing
`route_id` (string array), `breaks` (array of objects with string `type`, integer
`duration`, and integer-array `params`), and an explicit boolean
`replace_existing_breaks`. The SDK checks these field types and preserves the
entire body, including additional fields, array order, duplicates and full-width
integers. The service validates types of breaks, ranges and route eligibility;
the SDK does not infer parameter counts or add a replacement default.

The [official schema](https://github.com/route4me/route4me-json-schemas/blob/af8c169776ecf14fd9d565ba0ea411dcdae358a3/API5/route-breaks.json),
[Node request](https://github.com/route4me/route4me-nodejs-sdk/blob/16eea06670dda25fd48e630a18daf045b59c3d93/src/resources/routes.js#L628),
[Java variants](https://github.com/route4me/route4me-java-sdk/blob/40e714958b7eddff351ec92de58939f24fb47974/src/main/java/com/route4me/sdk/services/routing/breaks/RouteBreaksManager.java#L26)
and [.NET insertion method](https://github.com/route4me/route4me-net-core/blob/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/Managers/RouteManagerV5.cs#L521)
confirm this single production endpoint. The constructor API key is sent in the
query. HTTP/JSON/API errors use strict handling; `status` must be boolean, with
false reported as `ERR_API` and a missing/wrong-type status as `ERR_JSON`.
The full parsed response and raw reply remain available. No retries, polling
or additional requests are made; an empty 202 response is an error.

With `ROUTE4ME_API_KEY` set, select one explicit write:

```text
./build/test/RouteBreaks elapsed ELAPSED.json
./build/test/RouteBreaks locations LOCATIONS.json
./build/test/RouteBreaks service SERVICE.json
./build/test/RouteBreaks travel TRAVEL.json
./build/test/RouteBreaks time-of-day TIME.json
./build/test/RouteBreaks insert BODY.json
```

Each named example checks that the body contains its matching break type and
sends it unchanged. The generic `insert` action also accepts mixed break types.
For example, `ELAPSED.json` contains:

```json
{"route_id":["ROUTE_ID"],"breaks":[{"type":"certain_number_of_total_elapsed_time","duration":900,"params":[3600]}],"replace_existing_breaks":false}
```

For the other examples, use the same object shape with the following fields:

| File | `breaks[0].type` | Example `params` |
| --- | --- | --- |
| `LOCATIONS.json` | `certain_number_of_locations` | `[7]` |
| `SERVICE.json` | `certain_number_of_service_time` | `[3600]` |
| `TRAVEL.json` | `certain_number_of_travel_time` | `[1800]` |
| `TIME.json` | `approximate_time_of_day` | The intended integer time parameters |

The first four body examples follow the [official cURL fixtures](https://github.com/route4me/route4me-curl/tree/643121fcc1fec191296281da8d972f9c5e432346/API_5/Linux/RouteBreaks).
The schema also lists `approximate_time_of_day`, but does not define the integer
time parameter units; supply the service contract's values rather than assuming
a conversion. Choose `replace_existing_breaks` deliberately: true requests
replacement of existing breaks. The example prints only status, and without
arguments only usage. Hosted offline fixtures cover every listed type, response
errors and request reuse with dummy credentials and simulated transport.

### Route filtering and insertion lookup

`get_routes_by_filter_v51(body)` sends one JSON POST to
`https://wh.route4me.com/modules/api/v5.1/routes`. Put filters, timezone,
ordering and pagination in the object. The complete object response with its
`data` array, page links, metadata and route IDs is retained. This is distinct
from the v5.0 route collection/list and webapi endpoints.

`lookup_routes_for_new_destination_v5(body)` sends one JSON POST to
`https://wh.route4me.com/modules/api/v5.0/routes/lookup-for-new-destination`.
It returns a candidate array with predicted insertion metrics. It does not
insert a destination or choose a candidate automatically. Supply the location,
insertion mode and ranking options, using a scheduled date or explicit route
IDs as appropriate. Both methods copy the whole object unchanged, add only the
constructor key in the query, and leave field/range validation to the service.
No defaults, automatic pagination or follow-up writes are added.

The pinned [.NET manager](https://github.com/route4me/route4me-net-core/blob/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/Managers/RouteManagerV5.cs)
and [request models](https://github.com/route4me/route4me-net-core/tree/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/QueryTypes/V5)
define these two distinct operations. Java's timezone route search and dynamic
insertion lookup use the same respective paths. Official cURL
[filter](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/API_5/Linux/Routes/get_routes_by_timezone.sh)
and [lookup](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/API_5/Linux/Routes/lookup_route_for_new_destination.sh)
requests confirm JSON bodies and API-key query authentication.

`RouteFilterLookup` prints usage without arguments. To explicitly submit a query,
set `ROUTE4ME_API_KEY` and select one action:

```sh
./build/test/RouteFilterLookup filter FILTER.json
./build/test/RouteFilterLookup lookup LOOKUP.json
```

For example, `FILTER.json` can contain:

```json
{"filters":{"schedule_date":["2030-01-01","2030-01-31"]},"timezone":"UTC","page":1,"per_page":30,"order_by":[["route_created_unix","desc"]]}
```

And `LOOKUP.json` can contain:

```json
{"route_info_server":"v5","scheduled_for":"2030-01-01","lat":39.96,"lng":-83.01,"insert_mode":"optimal_anywhere","recommend_by":"duration","lookup_results_limit":5}
```

Both calls use strict HTTP/JSON handling, preserve complete raw/parsed replies,
and reject an unexpected response shape. `RouteFilterLookupRequestTest` uses
the shared simulated transport for request/body preservation, errors and reuse;
hosted checks also build the example and exercise its usage without a key.

### V5 route lists and datatables

Two further listing contracts are exposed explicitly:

| Method | Request |
| --- | --- |
| `get_routes_web_v5(options)` | GET `https://wh.route4me.com/modules/webapi/v5.0/routes` |
| `get_routes_list_v5(data, options)` | POST `https://wh.route4me.com/modules/api/v5.0/routes/list` |

The web GET is documented by the [official schema](https://github.com/route4me/route4me-json-schemas/blob/af8c169776ecf14fd9d565ba0ea411dcdae358a3/API5/addon-routes.json)
and [cURL request](https://github.com/route4me/route4me-curl/blob/c96af7da7f3fbd11b71b84e172c10e32401d619c/API_5/Windows/AddonRoutes/view_routes.bat).
Its query options include `limit`/`offset`, comma-separated `route_id`, integer
`start_date`/`end_date`, `query`, boolean `directions`/`notes`, and
`route_path_output` (`Points`, `Encoded` or `None`). The API POST is the distinct
[.NET GetRoutesList request](https://github.com/route4me/route4me-net-core/blob/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/Managers/RouteManagerV5.cs#L113),
also shown in the [cURL list request](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/API_5/Linux/Routes/get_routes_list.sh).
Put its route selection in the JSON body, for example
`{"filters":{"route_id":"ROUTE_A,ROUTE_B"}}`. Body fields are preserved exactly;
query `route_id` is not moved into the body or used to replace an explicit filter.

Both methods copy their inputs, accept non-null scalar query values, encode
names/values, preserve full-width numeric values, and use the constructor API
key in the query. The complete JSON response, including `data`, `links`, `meta`
and additional fields, remains available through `get_json_resp()`; the raw
reply is available through `get_raw_resp()`. Non-2xx, empty, malformed and API
error replies use the existing strict error handling. Each method makes one
request without following pagination links or substituting another endpoint.

With `ROUTE4ME_API_KEY` set, select one read explicitly:

```text
./build/test/RouteListingEndpoints web QUERY.json
./build/test/RouteListingEndpoints api BODY.json QUERY.json
```

For example, `QUERY.json` can contain `{"limit":10,"offset":0}` and `BODY.json`
can contain the `filters` object above or `{}`. Running without arguments only
prints usage. Hosted offline tests simulate both contracts with dummy
credentials, preserving response metadata and checking errors and request reuse.

These methods use `https://wh.route4me.com/modules/api/v5.0/routes`:

| Method | Request |
| --- | --- |
| `get_routes_v5(data, options)` | POST collection, object body and scalar query options |
| `get_routes_paginated_v5(options)` | GET `/paginate` |
| `get_routes_fallback_paginated_v5(options)` | GET `/fallback/paginate` |
| `get_routes_fallback_v5(options)` | GET `/fallback` |
| `get_route_datatable_v5(data)` | POST `/datatable` |
| `get_route_fallback_datatable_v5(data)` | POST `/fallback/datatable` |
| `get_route_datatable_config_v5()` | GET `/datatable/config` |
| `get_route_fallback_datatable_config_v5()` | GET `/fallback/datatable/config` |

The [official cURL route examples](https://github.com/route4me/route4me-curl/tree/643121fcc1fec191296281da8d972f9c5e432346/API_5/Linux/Routes),
[PHP route requests](https://github.com/route4me/route4me-php-sdk/blob/cae844c1b64852447acc6c50fe08b0c09ab909b6/src/Route4Me/V5/Routes/AddonRoutesApi/Route.php)
and [.NET route manager](https://github.com/route4me/route4me-net-core/blob/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/Managers/RouteManagerV5.cs#L79)
document these distinct paths. Some older .NET pagination/fallback wrappers are
marked obsolete; the matching endpoint variants are also present in the pinned
PHP and cURL examples. The C++ methods make only the selected request and do not
switch endpoints or fetch additional pages automatically.

Query options must be an object of non-null scalars. Common options are `limit`
and `offset` for the collection POST, `page` and `per_page` for pagination, and
comma-separated `route_id` or other route query fields for fallback reads.
Numeric query values retain their full width, booleans use `1`/`0`, and the
constructor API key overrides an `api_key` option. JSON object bodies are copied
unchanged, including nested filters, array order and duplicates, nulls and wide
integers. Datatable bodies can contain `query`, `filters`, `directions`, `notes`,
`page`, `per_page`, `order_by` and `timezone`. The service validates filter fields.

The complete JSON reply remains available through `get_json_resp()` and
`get_raw_resp()`, preserving arrays, pagination metadata and configuration objects.
New calls reject non-2xx, empty, malformed and API-error responses. Existing v4
route reads retain their behavior. Query options selecting a non-JSON response
are incompatible with these JSON methods.

Set `ROUTE4ME_API_KEY`, then choose one read:

```text
./build/test/RouteListsV5 list BODY.json QUERY.json
./build/test/RouteListsV5 page QUERY.json
./build/test/RouteListsV5 fallback-page QUERY.json
./build/test/RouteListsV5 fallback QUERY.json
./build/test/RouteListsV5 datatable BODY.json
./build/test/RouteListsV5 fallback-datatable BODY.json
./build/test/RouteListsV5 config
./build/test/RouteListsV5 fallback-config
```

For collection listing, `BODY.json` can be `{}` and `QUERY.json` can be
`{"limit":10,"offset":0}`. For pagination use `{"page":1,"per_page":10}`.
A datatable body can be `{"query":"","page":1,"per_page":10,"timezone":"America/New_York"}`.
The list and pagination commands also accept omitted files to use empty objects.
No arguments print usage without a request. Hosted CI builds the example and
checks every endpoint using simulated transport and dummy credentials.

### Reading and replacing recurring schedules

Four additional methods use `https://wh.route4me.com/modules/api/v5.0/recurring-routes`
with the constructor API key in the query:

| Method | Request |
| --- | --- |
| `get_schedule(schedule_uid)` | GET `/schedules/{schedule_uid}` |
| `get_route_schedule(route_id)` | GET `/route-schedules/{route_id}` |
| `get_route_schedule_preview(route_id, start, end)` | GET `/route-schedules/{route_id}/preview` with date query strings |
| `replace_route_schedule(route_id, data)` | PUT `/route-schedules/replace/{route_id}` with an unchanged JSON object |

The pinned [.NET schedule manager](https://github.com/route4me/route4me-net-core/blob/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/Managers/SchedulesManagerV5.cs#L128)
and [PHP schedule requests](https://github.com/route4me/route4me-php-sdk/blob/cae844c1b64852447acc6c50fe08b0c09ab909b6/src/Route4Me/V5/RecurringRoutes/Schedules.php#L62)
identify these distinct operations. IDs must be nonempty and are encoded as one
path component. Preview `start` and `end` are nonempty date strings, normally
`YYYY-MM-DD`; the service validates their format and range.

Replacement data can contain `member_id`, `vehicle_id`, `schedule_uid`, `name`,
`schedule_blacklist`, `advance_interval`, `advance_schedule_interval_days`,
`schedule` and `timezone`. The full object is preserved, including unknown fields,
wide integers, duplicate array entries and nulls. The PHP documentation represents
`schedule` as a JSON string, while the .NET model uses an array; this wrapper does
not convert either representation or choose a schedule for the caller.

These new methods retain the complete parsed/raw JSON response and reject
non-2xx, empty, malformed and API-error replies. The existing schedule list,
update and delete methods keep their behavior. Replacement is one explicit PUT;
the example does not create or delete other schedules.

With `ROUTE4ME_API_KEY` set, select one operation:

```text
./build/test/RecurringScheduleOperations schedule SCHEDULE_UID
./build/test/RecurringScheduleOperations route ROUTE_ID
./build/test/RecurringScheduleOperations preview ROUTE_ID 2026-12-01 2026-12-31
./build/test/RecurringScheduleOperations replace ROUTE_ID BODY.json
```

For example, a replacement object can contain `{"schedule_uid":"SCHEDULE_UID","member_id":12345}`;
the service determines required fields for the selected route. No arguments print
usage without a request. Hosted CI builds the example and checks the request/error
contracts with simulated transport and dummy credentials, without live API calls.

### V5 route status

The following methods use `https://wh.route4me.com/modules/api/v5.0/route-status`
and the constructor API key in the query:

| Method | Request |
| --- | --- |
| `get_route_status(route_id)` | GET `/{route_id}` |
| `get_route_status_history(route_id, options)` | GET `/{route_id}/history` |
| `update_route_status(route_id, data)` | POST `/{route_id}` with an unchanged JSON object |
| `rollback_route_status(route_id)` | GET `/{route_id}/rollback` (changes status) |
| `set_routes_planned(route_ids)` | POST `/planned` with `{"route_ids":[...]}` |

These are the five operations in the pinned [Node request definitions](https://github.com/route4me/route4me-nodejs-sdk/blob/16eea06670dda25fd48e630a18daf045b59c3d93/src/resources/routes.js#L637)
and [.NET manager](https://github.com/route4me/route4me-net-core/blob/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/Managers/RouteStatusManagerV5.cs#L30).
The [official status model](https://github.com/route4me/route4me-json-schemas/blob/af8c169776ecf14fd9d565ba0ea411dcdae358a3/RouteStatus.json)
also identifies the production v5 endpoint. Each route ID is nonempty and encoded
as one path component. History options are an object of non-null scalar values;
documented options are `order_by` (`asc` or `desc`) and integer Unix timestamps
`start` and `end`. Numeric query values retain their full width. Options are copied,
and an `api_key` option cannot replace the constructor credential.

An update body normally contains `status` (`planned`, `started`, `paused` or
`completed`), `lat`, `lng` and optional `event_timestamp`. The object is passed
unchanged; validation of status transitions and service-specific fields remains
with the service. Planned route IDs must be a nonempty array of nonempty strings;
their order and duplicates are preserved. Rollback and writes make only the
explicitly requested call, without retries or automatic follow-up changes.

Successful JSON remains available through `get_json_resp()` and `get_raw_resp()`:
status reads/updates return the status object, while history and planned responses
contain a `data` array. The SDK retains the complete JSON instead of converting
the string `status` to a boolean. Non-2xx, empty, malformed and API-error responses
are errors. Existing v4 route and destination methods keep their behavior.

Set `ROUTE4ME_API_KEY` and select one operation:

```text
./build/test/RouteStatusV5 get ROUTE_ID
./build/test/RouteStatusV5 history ROUTE_ID OPTIONS.json
./build/test/RouteStatusV5 update ROUTE_ID BODY.json
./build/test/RouteStatusV5 rollback ROUTE_ID
./build/test/RouteStatusV5 planned ROUTE_IDS.json
```

For example, `OPTIONS.json` can contain `{"order_by":"asc","start":0,"end":1700000000}`,
`BODY.json` can contain `{"status":"paused","lat":38.178844,"lng":-85.774864,"event_timestamp":1700000000}`,
and `ROUTE_IDS.json` is an array such as `["ROUTE_A","ROUTE_B"]`. Running the example
without arguments prints usage only. Hosted tests simulate all transfers with
dummy credentials and exercise requests, error handling and repeated use offline.

### V5 route stop status

`update_route_stop_status(destination_ids, status)` sends one JSON POST to
`https://wh.route4me.com/modules/api/v5.0/route-stop-status`, using the constructor
API key in the query. Supply a nonempty array of JSON integer destination IDs
and exactly one of `Skipped`, `Completed`, `Failed` or `Empty`. The request is
`{"destination_ids":[785757406],"status":"Completed"}`. Integer width, order and
duplicate IDs are preserved; string, floating-point and boolean IDs are rejected.
The service validates the selected IDs and status transition. This operation
changes destination statuses and leaves the whole-route status methods above
unchanged.

Success requires a JSON object with boolean `status:true`. Boolean false returns
`ERR_API`; a missing or incorrectly typed status returns `ERR_JSON`. All response
fields remain available through `get_json_resp()`, with the original body in
`get_raw_resp()`. HTTP failures, empty replies and malformed or ambiguous JSON
are errors. The SDK makes no automatic retry or follow-up request.

The request follows the [Node method](https://github.com/route4me/route4me-nodejs-sdk/blob/16eea06670dda25fd48e630a18daf045b59c3d93/src/resources/routes.js#L758),
[official input schema](https://github.com/route4me/route4me-json-schemas/blob/af8c169776ecf14fd9d565ba0ea411dcdae358a3/RouteAddressStatus.json)
and [cURL example](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/API_5/Linux/Routes/update_route_stop_status.sh).
The [.NET manager](https://github.com/route4me/route4me-net-core/blob/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/Managers/RouteStatusManagerV5.cs)
returns the [boolean status model](https://github.com/route4me/route4me-net-core/blob/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/DataTypes/V5/StatusResponse.cs).

Set `ROUTE4ME_API_KEY`, put the selected destination IDs in a JSON file such as
`[785757406,785757407]`, and explicitly request the write:

```text
./build/test/RouteStopStatus set Completed DESTINATION_IDS.json
```

No arguments print usage without a request. Hosted CI checks that usage path
and the deterministic request/error/reuse regressions with simulated transport
and dummy credentials, without contacting a provider.

### Account and webinar registration

`register_account(fields)` and its `(fields, options)` overload send one POST to
`https://api.route4me.com/actions/register_action.php` using
`application/x-www-form-urlencoded`. Supply a JSON object of string values using
the wire field names, such as `strEmail`, `strFirstName`, `strLastName`,
`strPassword_1`, `strPassword_2`, `chkTerms`, `strIndustry` and `device_type`.
The two password fields and terms choice are supplied explicitly by the caller.
The SDK adds `format=json` when omitted and rejects another format; otherwise
form values, including empty strings, are preserved. It does not repeat a
password, accept terms or choose a plan automatically.

Optional query fields include string `plan` and integer `member_type`.
Other non-null scalar query fields are forwarded, with the constructor API key
taking precedence. An empty constructor key is omitted, supporting registration
before an account has a key. Caller objects are never changed.

`register_for_webinar(fields)` sends one form-encoded POST to
`https://api.route4me.com/actions/webinar_register.php` with constructor API-key
query authentication. Supply all seven string fields: `email_address`,
`first_name`, `last_name`, `phone_number`, `company_name`, `member_id` and
`webiinar_date`. The last name deliberately preserves the documented spelling;
`webinar_date` is not substituted for it. Additional string fields are preserved.

Both operations require a successful HTTP response containing boolean
`status:true`. A false status returns `ERR_API`; missing or incorrectly typed
status returns `ERR_JSON`. Parsed response details remain in `get_json_resp()`
and the original body in `get_raw_resp()`. HTTP errors, empty replies and
malformed or ambiguous JSON are errors. There are no retries or redirects for
these POST requests. Registration replies may include an API key and session
credentials, so the example prints only success or an SDK error code.

Account form encoding and response fields are documented by the
[Java implementation](https://github.com/route4me/route4me-java-sdk/blob/40e714958b7eddff351ec92de58939f24fb47974/src/main/java/com/route4me/sdk/services/users/UsersManager.java#L53)
and [.NET implementation](https://github.com/route4me/route4me-net-core/blob/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/Route4MeManager.cs#L2102).
The [Python webinar method](https://github.com/route4me/route4me-python-sdk/blob/ba72e2f1bc3a0e63f921b3ab6212cccac027b6fc/route4me/members.py#L164)
establishes its form fields and API host; the
[Go method](https://github.com/route4me/route4me-go-sdk/blob/725323655d28f11dfdd58fa0ae76a93db9989994/users/users.go#L41)
uses a JSON status response. These wrappers choose the form-encoded request
variants; existing authentication and upload methods keep their behavior.

Choose an explicit operation and provide data through files:

```text
./build/test/Registration account ACCOUNT_FORM.json ACCOUNT_QUERY.json
./build/test/Registration webinar WEBINAR_FORM.json
```

The optional account query file can contain `{"plan":"free"}`. Form file values
are strings. Set `ROUTE4ME_API_KEY` for webinar registration; it is optional for
account registration. The example submits only the selected registration.
Hosted CI builds the example and runs its no-argument usage and offline
simulated-transport checks without creating accounts or registering attendees.

### Optimization profiles

The v5 optimization-profile methods use
`https://wh.route4me.com/modules/api/v5.0/optimization-profiles` with the
constructor's API key in the query:

| Method | Request relative to that base |
| --- | --- |
| `get_optimization_profiles_v5()` | GET `/data-list` |
| `get_optimization_profile_v5(id)` | GET `/{id}` |
| `create_optimization_profile_v5(data)` | POST collection |
| `update_optimization_profile_v5(id, data)` | PUT `/{id}` |
| `delete_optimization_profile_v5(id)` | DELETE `/{id}` |
| `save_optimization_profile_entities_v5(data)` | POST `/save-entities` |
| `delete_optimization_profile_entities_v5(data)` | POST `/delete-entities` |

IDs must be nonempty and are encoded as single path components. Create and
update send the supplied JSON object unchanged, including explicit false,
null and nested values. For example, a profile file can contain
`{"profile_name":"Deliveries","is_default":false}`. The service validates
profile fields; the SDK does not infer defaults or flatten the response.

Entity operations accept an object with a nonempty `items` array of objects.
A save file can contain
`{"items":[{"guid":"eaa","id":"PROFILE_ID","parts":[{"guid":"pav","data":{"append_date_to_route_name":true}}]}]}`;
parts may also contain `config`. A deletion file can contain
`{"items":[{"id":"PROFILE_ID"}]}`. Item order, duplicates and nested data
are preserved. Entity deletion is a POST with this body, distinct from deleting
one profile with DELETE and a path ID.

The list returns its `items` envelope, individual create/get/update replies
retain `data`, and entity operations retain their `items` response. All replies
remain accessible through `get_json_resp()` and `get_raw_resp()`. Profile DELETE
requires boolean `status:true`; false returns `ERR_API`, and missing or
incorrectly typed status returns `ERR_JSON`. HTTP failures, empty responses
(including 202/204), malformed JSON and duplicate keys are errors. These methods
do not retry writes or follow extra pages.

The paths and response models follow the
[.NET manager](https://github.com/route4me/route4me-net-core/blob/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/Managers/OptimizationProfileManagerV5.cs),
[Python list endpoint](https://github.com/route4me/route4me-python-sdk/blob/ba72e2f1bc3a0e63f921b3ab6212cccac027b6fc/route4me/api_endpoints.py)
and [cURL examples](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/API_5/OptimizationProfiles.md).
The list endpoint is `/data-list`; entity paths are `/save-entities` and
`/delete-entities`, replacing shortened paths in older operation catalogs.

Set `ROUTE4ME_API_KEY`, then select exactly one action:

```text
./build/test/OptimizationProfiles list
./build/test/OptimizationProfiles get PROFILE_ID
./build/test/OptimizationProfiles create PROFILE.json
./build/test/OptimizationProfiles update PROFILE_ID PROFILE.json
./build/test/OptimizationProfiles delete PROFILE_ID
./build/test/OptimizationProfiles save-entities ITEMS.json
./build/test/OptimizationProfiles delete-entities ITEMS.json
```

Hosted CI builds the example and runs its no-argument usage check and
deterministic simulated-transport regressions without provider calls.

### Batch order writes

Four methods write orders through
`https://wh.route4me.com/modules/api/v5.0/orders-platform`, using the constructor
API key in the query. Existing order methods keep their behavior.

| Method | Request | Body |
| --- | --- | --- |
| `batch_create_orders_v5(orders)` | POST `/batch-create` | `{"data":[orders]}` |
| `batch_delete_orders_v5(ids)` | POST `/batch-delete` | `{"order_ids":[ids]}` |
| `batch_update_orders_v5(ids, changes)` | POST `/batch-update` | `{"order_ids":[ids],"data":changes}` |
| `batch_update_orders_by_filters_v5(selection)` | PUT `/batch-update/filter` | The supplied object with `data` and explicit `search` and/or `filters` |

Order and ID arrays must be nonempty. Orders are JSON objects; IDs are nonempty
strings, preserving leading zeros and arbitrary string content. Changes, search
and filters are objects. Item order, duplicates, explicit false/null values,
full-width numbers and nested fields are preserved. No selection, default field
values or extra page is inferred. The service validates order fields and filter
meaning; an explicitly empty selection object can match broadly.

Create/delete require JSON with boolean `status`. Filtered update accepts that
variant or the PHP-documented `success` flag as a boolean or integer 0/1.
Explicit false/zero returns `ERR_API`; missing or incorrectly typed flags
return `ERR_JSON`. If both flags are present, either false flag is an error.
An optional `async` field must be boolean. A successful reply with `async:true`
means accepted asynchronous processing, not verified completion. Updates by IDs
return an order array, including a valid empty array. Complete replies remain
available through `get_json_resp()` and `get_raw_resp()`.

All four methods reject HTTP errors, malformed/ambiguous JSON and empty replies,
including empty 202/204. No header-only job result is inferred. There are no
automatic retries or polling. The
[.NET manager](https://github.com/route4me/route4me-net-core/blob/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/Managers/OrderManagerV5.cs#L271)
uses JSON `status`/`async` models, while the
[PHP filtered update](https://github.com/route4me/route4me-php-sdk/blob/cae844c1b64852447acc6c50fe08b0c09ab909b6/src/Route4Me/V5/Orders/Orders.php#L309)
checks `success`. The
[cURL requests](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/API_5/Linux/Orders/batch_create_orders.sh)
establish the production host and API-key query authentication.

Set `ROUTE4ME_API_KEY` and choose one explicit write action:

```text
./build/test/BatchOrders create ORDERS.json
./build/test/BatchOrders delete IDS.json
./build/test/BatchOrders update IDS.json CHANGES.json
./build/test/BatchOrders update-filter SELECTION.json
```

An ID file is an array such as `["001a","002b"]`. A selection file can contain
`{"data":{"is_pending":false},"filters":{"order_ids":["001a"]}}`.
The example prints only request outcomes and returned-order counts, and makes
no follow-up requests. Hosted CI builds it and runs no-argument usage plus
deterministic simulated-transport regressions without provider calls.

### Creating recurring routes and checking copies

`create_master_route(data)` sends a JSON object to
`POST https://wh.route4me.com/modules/api/v5.0/recurring-routes/master-routes`.
Fields can include `route_id`, `route_name`, `member_id`, `vehicle_id`,
`schedule_uid`, `name`, `schedule_blacklist`, `advance_interval`,
`advance_schedule_interval_days`, `schedule`, `timezone` and `sync`.
The object is sent unchanged, including the PHP/cURL JSON-string or .NET array
representation of `schedule`. No schedule defaults or synchronization choice
are supplied. The service validates these fields.

`create_route_schedule(data)` sends an unchanged object to POST
`/modules/api/v5.0/recurring-routes/route-schedules`, normally containing
`route_id`, `schedule_uid` and optional `member_id`/`vehicle_id`.
Both writes use the constructor API-key query. Master creation requires boolean
`status:true`; false returns `ERR_API`. Route-schedule creation requires its
`data` array envelope. Additional response fields are retained through
`get_json_resp()` and `get_raw_resp()`.

`check_scheduled_route_copy(route_id)` reads
`GET /modules/api/v5.0/recurring-routes/scheduled-routes/is-copy/{route_id}`
on the same host. The nonempty identifier is encoded as one path component.
The SDK returns zero for either boolean answer: read `get_json_resp()["status"]`
to distinguish a copied route from a route that is not a copy. Missing or
incorrectly typed status is `ERR_JSON`; false is not a request failure.

These contracts follow the [.NET manager](https://github.com/route4me/route4me-net-core/blob/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/Managers/SchedulesManagerV5.cs#L302),
[PHP operations](https://github.com/route4me/route4me-php-sdk/blob/cae844c1b64852447acc6c50fe08b0c09ab909b6/src/Route4Me/V5/RecurringRoutes/Schedules.php#L428)
and [cURL requests](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/API_5/Linux/RecurringRoutes/create_master_route.sh).
The shortened `schedules/is-copied` catalog label refers to the same
`scheduled-routes/is-copy/{route_id}` read, not an additional endpoint.
All three methods reject HTTP errors, empty replies and malformed/ambiguous
JSON. They do not add retries or polling. Existing schedule methods retain
their behavior.

Set `ROUTE4ME_API_KEY` and select one explicit operation:

```text
./build/test/MasterRouteSchedules master MASTER_ROUTE.json
./build/test/MasterRouteSchedules list-definitions
./build/test/MasterRouteSchedules create-definition SCHEDULE.json
./build/test/MasterRouteSchedules delete-definition SCHEDULE_ID keep-routes
./build/test/MasterRouteSchedules get-copies SELECTION.json
./build/test/MasterRouteSchedules schedule ROUTE_SCHEDULE.json
./build/test/MasterRouteSchedules is-copy ROUTE_ID
```

Schedule definitions use the `/recurring-routes/schedules` collection.
`get_schedules()` returns the unpaginated list and `create_schedule(data)`
sends the supplied definition. `delete_schedule(id)` keeps associated routes.
Pass `true` as its second argument or select `delete-routes` in the example
to request their deletion as well. For `get_scheduled_route_copies(selection)`,
supply `route_id`, `schedule_id` and `route_date` in the JSON object and read
`parent_route_id` and `scheduled_routes` from the reply.

A route-schedule file can contain `{"route_id":"ROUTE_ID","schedule_uid":"SCHEDULE_UID"}`.
The example prints the request outcome or boolean copy answer. Hosted CI builds
it and runs no-argument usage plus deterministic simulated-transport checks
without creating routes at the provider.

### V5 notes

The following methods use `https://wh.route4me.com/modules/api/v5.0/notes`:

| Method | Request |
| --- | --- |
| `create_note_v5(data)` | POST collection |
| `bulk_create_notes_v5(data)` | POST `/bulk-create` |
| `get_note_v5(note_id)` | GET `/{note_id}` |
| `update_note_v5(note_id, data)` | POST `/{note_id}` |
| `delete_note_v5(note_id)` | DELETE `/{note_id}` |
| `get_notes_by_route_v5(route_id, options)` | GET `/route/{route_id}` |
| `get_notes_by_destination_v5(destination_id, options)` | GET `/destination/{destination_id}` |
| `get_notes_custom_types_v5()` | GET `/custom-types` |
| `create_notes_custom_type_v5(definition)` | POST `/custom-types` |

These paths, JSON request bodies and API-key query authentication follow the
[official cURL examples](https://github.com/route4me/route4me-curl/tree/643121fcc1fec191296281da8d972f9c5e432346/API_5/Linux/Notes).
The [.NET manager](https://github.com/route4me/route4me-net-core/blob/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/Managers/NotesManagerV5.cs)
and [endpoint constants](https://github.com/route4me/route4me-net-core/blob/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/Consts.cs#L362)
corroborate the operations and response models. The separate
`/modules/webapi/v5.0/notes/routeNotes` API is not substituted for these paths.
Adding a note to a route uses the same collection POST as `create_note_v5`.

Create accepts a JSON object with nonempty string `route_id` and
`strNoteContents`. Other fields, including `address_id`, `destination_uuid`,
`strUpdateType`, coordinates, `device_type`, `custom_note_type` and `utc_time`,
are preserved. Update accepts an object of fields to change. Bulk creation
accepts an object with a nonempty `notes` array whose entries contain the two
required create fields; top-level fields such as `device_type` are retained.
Inputs are copied without rewriting arrays, nulls, nested values or integer
width. A JSON `file` or `upload_id` value passes through as supplied; these
methods do not open local paths or implement a binary attachment upload.

IDs are nonempty strings and are encoded as one path component. This supports
both decimal IDs and UUIDs without narrowing integers. Route/destination list
options are a JSON object with optional positive integer `page` and `per_page`;
additional non-null scalar query values pass through. The constructor key
overrides an `api_key` option. Each call performs one request without fetching
more pages, retrying or polling.

Create/get/update return a JSON note object. Route/destination lists retain the
full `data` array and pagination metadata. Delete requires boolean `status`;
bulk creation also retains its optional boolean `async` flag. A bulk response
with `async:true` acknowledges acceptance, not completion. The notes custom-type
methods retain an object containing boolean `status` and a `data` array. They
are distinct from `get_custom_note_types_v5`/`create_custom_note_type_v5`, which
target `/modules/api/v5.0/custom-note-type` and use `type`/`values` fields.
For `/notes/custom-types`, supply `note_custom_type`, a nonempty string array
`note_custom_type_values`, and optional `note_custom_field_type` (1–4).

All new methods apply strict HTTP/JSON error handling. False status is `ERR_API`,
and a missing or wrong-type required response field is `ERR_JSON`. Empty replies,
including empty 202/204, are errors. The complete parsed and raw replies remain
available through `get_json_resp()` and `get_raw_resp()`.

With `ROUTE4ME_API_KEY` set, select one operation explicitly:

```text
./build/test/NotesV5 create NOTE.json
./build/test/NotesV5 bulk-create BATCH.json
./build/test/NotesV5 get NOTE_ID
./build/test/NotesV5 update NOTE_ID CHANGES.json
./build/test/NotesV5 delete NOTE_ID
./build/test/NotesV5 route ROUTE_ID QUERY.json
./build/test/NotesV5 destination DESTINATION_ID QUERY.json
./build/test/NotesV5 custom-types
./build/test/NotesV5 create-custom-type TYPE.json
```

Example file contents:

| File | JSON |
| --- | --- |
| `NOTE.json` | `{"route_id":"ROUTE_ID","strNoteContents":"Delivery instructions"}` |
| `BATCH.json` | `{"notes":[{"route_id":"ROUTE_ID","strNoteContents":"Delivery instructions"}],"device_type":"web"}` |
| `CHANGES.json` | `{"strNoteContents":"Updated instructions"}` |
| `QUERY.json` | `{"page":1,"per_page":20}` |
| `TYPE.json` | `{"note_custom_type":"Delivery outcome","note_custom_type_values":["Received","Left at desk"],"note_custom_field_type":1}` |

Create, bulk-create, update, delete and custom-type creation modify data. The
example reports write status and prints JSON for reads. Running without
arguments only prints usage. Hosted offline regressions use simulated transfers
and dummy credentials to exercise all requests, response shapes, errors and
reuse with legacy notes and the separate custom-type endpoint.

### V5 destination writes

`update_route_destination_v5(data)` sends a JSON object unchanged using PUT
`https://wh.route4me.com/modules/api/v5.0/route-destinations`.
`delete_route_destination_v5(destination_id)` uses DELETE on the same endpoint
with one encoded, nonempty ID path component. Both use the constructor API key
in the query and preserve the returned destination object. They do not replace
the existing v4 or multipart destination APIs.

The [official update example](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/API_5/Windows/RouteDestinations/mark_address_as_visited.bat)
and [body](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/API_5/Windows/RouteDestinations/mark_address_as_visited_data.json)
identify one destination with `route_id` and integer `route_destination_id`,
then set `is_visited`, `lat` and `lng`. This is a single-destination object;
no multi-destination array contract is inferred from the catalog's plural label.
Fields and integer widths are retained and the service validates their values.
The [delete example](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/API_5/Windows/RouteDestinations/remove_route_destination.bat)
and [OpenAPI DELETE definition](https://github.com/route4me/route4me-json-schemas/blob/af8c169776ecf14fd9d565ba0ea411dcdae358a3/API5/route-destinations.json)
confirm a JSON destination response, not an empty success or boolean envelope.

HTTP failures, empty responses (including 202/204), malformed/duplicate JSON,
API errors and non-object replies return an error. The raw and parsed responses
remain available. The methods do not retry or issue a read-before-write request.

Set `ROUTE4ME_API_KEY`, then select one write explicitly:

```text
./build/test/RouteDestinationWrites update BODY.json
./build/test/RouteDestinationWrites delete DESTINATION_ID
```

For example, `BODY.json` can contain
`{"route_id":"ROUTE_ID","route_destination_id":123,"is_visited":true,"lat":38.1,"lng":-85.6}`.
The example reports only the request outcome. Running without arguments prints
usage without a request. Hosted offline tests use simulated transfers and dummy
credentials to cover both writes, response preservation, errors and handle reuse.

### Move addresses to a route

`move_addresses_from_route(target_route_id, route)` sends the complete route
object as a single JSON PUT to `https://api.route4me.com/api.v4/route.php`.
The query carries the API key and the target route ID. The service receives the
addresses in the supplied order, including their sequence numbers, depot flags
and any additional fields. Read the updated route through `get_json_resp()` or
the original response through `get_raw_resp()`. A redirect returns an HTTP error.

Set `ROUTE4ME_API_KEY` and run
`./build/test/RouteDestinationWrites move TARGET_ROUTE_ID BODY.json`. For example,
`BODY.json` can contain

```json
{"addresses":[{"route_destination_id":123,"sequence_no":1,"is_depot":false}]}
```

### Existing route query variants

The existing `get_route_directions`, `get_route_path_points` and `get_route`
methods cover the canonical v4 GET requests for directions, path points and
compressed path points. For compression, pass `route_id`,
`route_path_output:"Points"` and `compress_path_points:1` to `get_route`.
The [Node route getter](https://github.com/route4me/route4me-nodejs-sdk/blob/16eea06670dda25fd48e630a18daf045b59c3d93/src/resources/routes.js)
and [Python direction getter](https://github.com/route4me/route4me-python-sdk/blob/ba72e2f1bc3a0e63f921b3ab6212cccac027b6fc/route4me/route.py)
document those GET inputs. The existing SDK uses its v4 `www.route4me.com` host
and returns the original JSON without decoding or normalizing path data.

`get_street_address(int)` implements the integer-ID lookup at
`https://rapid.route4me.com/street_data/{id}/`, as in
[Node rapidGet](https://github.com/route4me/route4me-nodejs-sdk/blob/16eea06670dda25fd48e630a18daf045b59c3d93/src/resources/geocoding.js#L119).
This is the rapid street-data lookup, separate from v4 destination lookup and
single-address geocoding.

With `ROUTE4ME_API_KEY` set, the read-only example selects one request:

```text
./build/test/RouteReadVariants directions ROUTE_ID
./build/test/RouteReadVariants points ROUTE_ID
./build/test/RouteReadVariants compressed ROUTE_ID
./build/test/RouteReadVariants street 121
```

Two existing write interfaces also cover the documented variants:

```text
./build/test/RouteOperations update ROUTE_ID RECOMPUTE.json QUERY.json
./build/test/RouteOperations update-address ROUTE_ID DESTINATION_ID ADDRESS.json
```

For recomputation, `QUERY.json` is `{"recompute_directions":1}` and
`RECOMPUTE.json` contains the caller's parameters, for example
`{"parameters":{"member_id":123}}`, matching the
[official recompute request](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/Linux/Route/recompute_directions.sh).
The three-argument `update_route` sends the flag in the query and keeps the body
unchanged. `ADDRESS.json` may contain both `parameters` and an `addresses` array,
as accepted by `update_address` and the
[PHP reference](https://github.com/route4me/route4me-php-sdk/blob/cae844c1b64852447acc6c50fe08b0c09ab909b6/src/Route4Me/Route.php#L659).

To mark one destination as both visited and departed, save
`{"is_visited":true,"is_departed":true}` as `VISIT.json`. Supply both IDs
to send the flags in one PUT to `/api.v4/address.php`.
[Official cURL example](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/Linux/Addresses/mark_address_visited_and_departed.sh)

```text
./build/test/RouteOperations update-address ROUTE_ID DESTINATION_ID VISIT.json
```
These calls change account data. No defaults for member IDs or address values
are supplied. Hosted offline checks verify these exact existing request variants;
their public interfaces and response handling are unchanged.

### V5 route custom data

Four methods use the dedicated production routes API at
`https://wh.route4me.com/modules/api/v5.0`:

| Method | Request |
| --- | --- |
| `get_route_custom_data_v5(route_id)` | GET `/routes/{route_id}/custom-data` |
| `update_route_custom_data_v5(route_id, data)` | PUT `/routes/{route_id}/custom-data` |
| `get_bulk_route_custom_data_v5(route_ids)` | POST `/routes/custom-data/bulk` |
| `get_route_custom_data_keys_v5()` | GET `/routes/custom-data/keys` |

These are the distinct operations in the
[pinned .NET manager](https://github.com/route4me/route4me-net-core/blob/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/Managers/RouteCustomDataManagerV5.cs).
The older manager's read/bulk/keys methods delegate to the same implementation;
they do not require duplicate C++ wrappers. The
[official cURL requests](https://github.com/route4me/route4me-curl/tree/643121fcc1fec191296281da8d972f9c5e432346/API_5/Linux/Routes)
independently confirm the paths, JSON bodies and API-key query authentication.

Supply a nonempty string route ID, encoded as one path component. Update takes
a plain JSON object whose values are strings or null; no `custom_data` wrapper
is added. **Update replaces the complete dictionary: omitted keys are removed.**
The supplied object, including null values, is sent unchanged. Bulk read takes
a nonempty array of nonempty string IDs and sends `{"route_ids":[...]}` without
sorting, deduplicating or converting IDs to numbers.

Get/update preserve the returned dictionary, including an ordinary custom key
named `errors`. An incompatible dictionary containing a structured `errors`
field remains an API error. Bulk read preserves the full envelope and both
documented `data` variants (object or array), including null route dictionaries;
see the [.NET response converter](https://github.com/route4me/route4me-net-core/blob/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/DataTypes/V5/Routes/RouteCustomDataDictionaryConverter.cs).
Keys returns a string array. All calls enforce HTTP and strict JSON errors,
retain raw and parsed responses, and reject empty responses including 202/204.
Other SDK methods retain their existing error interpretation. There is no
implicit retry, read-before-write, pagination or polling.

With `ROUTE4ME_API_KEY` set, select one operation:

```text
./build/test/RouteCustomData get ROUTE_ID
./build/test/RouteCustomData replace ROUTE_ID DATA.json
./build/test/RouteCustomData bulk IDS.json
./build/test/RouteCustomData keys
```

`DATA.json` can contain `{"service_level":"priority","purchase_order":"PO 123"}`.
`IDS.json` contains an array such as `["ROUTE_ID_1","ROUTE_ID_2"]`.
Only `replace` writes data; it reports the outcome without printing custom
values. Read actions print JSON. No arguments print usage without a request.
Hosted offline tests use simulated transfers and dummy credentials to check
all four operations, body preservation, errors and reuse with other endpoints.

### V5 destination queries and columns

These methods use `https://wh.route4me.com/modules/api/v5.0/route-destinations`
with the constructor API key in the query:

| Method | Request suffix | Response |
| --- | --- | --- |
| `get_route_destination_v5(id)` | GET `/{id}` | Destination object |
| `get_route_destination_by_label_v5(code)` | GET `/sorting?label_code=...` | Destination context object |
| `get_route_destinations_by_order_v5(order_uuid)` | GET `/order/{order_uuid}` | Object with `items` array |
| `get_route_destination_columns_v5(key)` | GET `/columns?columns_configurator_key=...` | `categories`, `order`, `default_order` arrays |
| `get_route_destination_fields_v5()` | GET `/list/fields` | Object with `fields` array |
| `get_route_destinations_list_v5(data)` | POST `/list` | Object with `items` array |
| `get_route_destination_sequence_v5(data)` | POST `/sequence` | Object with `optimized_sequence` integer array |
| `update_route_destination_columns_v5(data)` | PUT `/columns` | Object with string-array `order` |

The [pinned .NET manager](https://github.com/route4me/route4me-net-core/blob/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/Managers/RouteDestinationsManagerV5.cs)
and [request/response models](https://github.com/route4me/route4me-net-core/tree/084c583ffa66cc7d9266db81384e578a73caaf8a/route4me-csharp-sdk/Route4MeSDKLibrary/DataTypes/V5/RouteDestinations)
define these distinct operations. The
[official cURL examples](https://github.com/route4me/route4me-curl/tree/643121fcc1fec191296281da8d972f9c5e432346/API_5/Linux/RouteDestinations)
corroborate production URLs, query-key authentication and JSON bodies.

IDs and selectors are nonempty strings; each path ID or query value is encoded
without narrowing numeric text. List requests require an object named `filters`.
Other fields, including `fields`, `order_by`, `page`, `per_page`, `timezone` and
nested `route` filters, remain in the copied JSON body. The service validates
their detailed constraints. Each invocation reads one page without automatic
pagination or fallback requests.

Sequence requests contain a nonempty `coordinates` array of objects with
numeric `lat` and `lng`. The response contains zero-based positions into that
input array. The SDK preserves the array order and response without applying
the result to a route. Column updates require string `columns_configurator_key`
and a string array named `order`; order and duplicate entries are retained.

All complete response objects and their additional fields remain accessible
through `get_json_resp()` and `get_raw_resp()`. New calls enforce HTTP and strict
JSON errors, required response shapes and empty-body failures, including empty
202/204. There are no implicit retries or follow-up writes.

With `ROUTE4ME_API_KEY` set, select one action:

```text
./build/test/RouteDestinationQueries get DESTINATION_ID
./build/test/RouteDestinationQueries label "BOX 123 & fragile"
./build/test/RouteDestinationQueries order ORDER_UUID
./build/test/RouteDestinationQueries columns CONFIG_KEY
./build/test/RouteDestinationQueries fields
./build/test/RouteDestinationQueries list LIST.json
./build/test/RouteDestinationQueries sequence COORDINATES.json
./build/test/RouteDestinationQueries save-columns COLUMNS.json
```

Example request files:

| File | JSON |
| --- | --- |
| `LIST.json` | `{"filters":{"route_id":"ROUTE_ID"},"fields":["route_destination_id","sequence_no"],"page":1,"per_page":100}` |
| `COORDINATES.json` | `{"coordinates":[{"lat":50.4501,"lng":30.5234},{"lat":51.5074,"lng":-0.1278}]}` |
| `COLUMNS.json` | `{"columns_configurator_key":"CONFIG_KEY","order":["destination_alias","sequence_no"]}` |

Only `save-columns` changes saved data; it reports status instead of printing
the response. Other actions print JSON. No arguments print usage without a
request. Hosted offline fixtures exercise all eight operations and their error
and reuse paths with simulated transfers and dummy credentials.

### Legacy route form actions

`rename_route(route_id, route_name)` sends one URL-encoded POST to
`https://api.route4me.com/actions/route/rename_route.php`. The body contains
`route_id` and `route_name`; the query contains the constructor API key and
`format=json`. The [Java request](https://github.com/route4me/route4me-java-sdk/blob/40e714958b7eddff351ec92de58939f24fb47974/src/main/java/com/route4me/sdk/services/routing/RoutingManager.java#L265)
and [response model](https://github.com/route4me/route4me-java-sdk/blob/40e714958b7eddff351ec92de58939f24fb47974/src/main/java/com/route4me/sdk/services/routing/RouteRenamedStatus.java)
define this contract; the [official cURL example](https://github.com/route4me/route4me-curl/blob/643121fcc1fec191296281da8d972f9c5e432346/Linux/Route/rename_route.sh)
confirms the same production URL and form fields. A boolean `success` is
required: false returns `ERR_API`; a missing/nonboolean value returns `ERR_JSON`.
The complete response remains available through the response accessors.

`export_route_legacy(route_id, format)` follows the
[Python export request](https://github.com/route4me/route4me-python-sdk/blob/ba72e2f1bc3a0e63f921b3ab6212cccac027b6fc/route4me/route.py#L388):
POST `https://api.route4me.com/actions/route/export_current_route.php` with
URL-encoded `route_id` and `strExportFormat` in the body and constructor key in
the query. It returns the response bytes in `get_raw_resp()` and leaves parsed
JSON null, including for an empty successful export. Python marks this legacy
operation deprecated and recommends its v5 export; the existing C++
`export_route_v5` remains a separate method with its own path and fields.
No endpoint alias or live-service availability is inferred from these sources.

Both methods reject empty required strings, encode reserved/UTF-8/NUL bytes,
and check HTTP failures. Neither retries a request. Set `ROUTE4ME_API_KEY` and
choose an explicit action:

```sh
./build/test/LegacyRouteForms rename ROUTE_ID "New route name"
./build/test/LegacyRouteForms export ROUTE_ID csv route.csv
```

Rename changes the selected route's name. Export writes the returned bytes to
the supplied file. No arguments print usage without a request. The offline
fixture checks the exact forms, response handling, error recovery and reuse
with existing JSON, raw and job requests; no provider calls are needed.

### More examples

`export_route_v5(route_id, format, all_custom_fields, columns)` returns a
synchronous route export in `get_raw_resp()`. The defaults request CSV with
all custom fields. Columns are optional and retain their supplied order. To
write the returned bytes to a file, set `ROUTE4ME_API_KEY` and run
`RouteExport ROUTE_ID route.csv csv false address city`.

To list the account's v5 custom note types, use `get_custom_note_types_v5()`
or run `CustomNoteTypes list`. To create one, pass an object such as
`{"type":"Delivery outcome","values":["Received","Left at desk"]}` to
`create_custom_note_type_v5(definition)` or run `CustomNoteTypes create DEFINITION.json`.
Both use `/modules/api/v5.0/custom-note-type` and return the server JSON through
`get_json_resp()`. The example reads the account key from `ROUTE4ME_API_KEY`.

For the v4 collection at `/api.v4/note_custom_types.php`, use
`get_custom_note_types_v4()`, `create_custom_note_type_v4(definition)` and
`delete_custom_note_type_v4(id)`. The example actions are `list-v4`,
`create-v4 DEFINITION.json` and `delete-v4 ID`. On a successful create or
delete, the reply includes the service's `result` and `affected` count.

To submit a device license verification, set `ROUTE4ME_API_KEY` and run
`./build/test/VerifyDeviceLicense DEVICE_ID DEVICE_TYPE` with the device's
identifier and type (for example, `ipad`). The service can create a device
record. In an application, read its JSON reply through `get_json_resp()`
after `verify_device_license()` returns zero.

Use `submit_user_license_purchase(purchase)` to submit an in-app purchase receipt.
The JSON object must contain `member_id`, `session_guid`, `device_id`,
`device_type`, `subscription_name`, `token`, `payload` and `format`. The SDK
sends the object once and preserves the service's response bytes in
`get_raw_resp()`. A zero return code means the service returned HTTP success.
Use the response in the requested format to determine the purchase outcome.

Set `ROUTE4ME_API_KEY` and run `SubmitUserLicensePurchase PURCHASE.json` to
submit a receipt from a file. This operation can change the account's licenses.
The older `purchase_user_license()` entry point retains its historical behavior.

To authenticate a member, set `ROUTE4ME_API_KEY`, `ROUTE4ME_MEMBER_EMAIL`
and `ROUTE4ME_MEMBER_PASSWORD` in the environment, then run
`./build/test/Login authenticate`. The example prints the SDK request status.

Set `ROUTE4ME_API_KEY` and run `./build/test/GetOrderById ORDER_ID` to
retrieve one order. To update it, put the numeric `order_id` and the order
fields to submit in a JSON object, for example
`{"order_id":12345,"address_alias":"Receiving desk"}`. Run
`./build/test/UpdateOrder order.json` to apply those changes to that order.

For reverse geocoding, set `ROUTE4ME_API_KEY` and run
`./build/test/ReverseGeocoding 33.945705,-118.391105` to retrieve an address
for those coordinates. Running the example without arguments prints usage.

Please see test/*.cpp for more examples, which are to demonstrate examples of Route & GPS calls and some optimization problems (single driver, round trip, multiple driver, time window, re-optimization).

...

**See other interesting video tutorials about Different Types of Routes [here](http://support.route4me.com/route-planning-help.php?id=manual0:tutorial2)**

-------------------
