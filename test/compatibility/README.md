# Existing consumer compatibility check

Hosted CI extracts the public include tree from master commit
`e6dabfec69fd780da0fba9938903788dc14784ee`, immediately before PR #153 merged.
The consumer object is compiled with those headers and the SDK's JsonCpp
dependency. It does not inherit the current SDK target's include path. CMake
also verifies the pinned `route4me.h` content hash.

That object then links the current `route4me` static library and calls the public
`get_route_q` entry point. A dummy libcurl transport checks the encoded request
and delivers response chunks, including an error followed by a successful
request. No service credentials or live transfers are used.

This checks an existing consumer's construction, linking, request execution,
inline result access and destruction. It is not complete ABI coverage. The SDK
currently provides a static library target; no shared SDK build is introduced.
The usual SDK and example build behavior is unchanged when
`ROUTE4ME_COMPATIBILITY_INCLUDE_DIR` is omitted.

Refs #138.
