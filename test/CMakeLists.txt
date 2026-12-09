if(BUILD_TESTING)
    add_executable(PublicApiTest PublicApiTest.cpp)
    target_link_libraries(PublicApiTest PRIVATE route4me)
    add_test(NAME PublicApiTest COMMAND PublicApiTest)

    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        include(CheckLinkerFlag)
        set(curl_wrap_flags "LINKER:--wrap=curl_easy_setopt,--wrap=curl_easy_perform,--wrap=curl_easy_reset")
        check_linker_flag(CXX "${curl_wrap_flags}" ROUTE4ME_LINKER_HAS_WRAP)
        if(ROUTE4ME_LINKER_HAS_WRAP)
            add_subdirectory(compatibility)
            add_executable(StartupPageMeasurement EXCLUDE_FROM_ALL StartupPageMeasurement.cpp SimulatedCurl.cpp)
            target_link_libraries(StartupPageMeasurement PRIVATE route4me)
            target_link_options(StartupPageMeasurement PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_executable(ResponseMemoryMeasurement EXCLUDE_FROM_ALL ResponseMemoryMeasurement.cpp SimulatedCurl.cpp)
            target_link_libraries(ResponseMemoryMeasurement PRIVATE route4me)
            target_link_options(ResponseMemoryMeasurement PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")

            if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64|AMD64)$" AND CMAKE_SIZEOF_VOID_P EQUAL 8)
                add_executable(ResponseOwnershipMeasurement EXCLUDE_FROM_ALL
                    ResponseMemoryMeasurement.cpp ResponseOwnershipCounters.cpp SimulatedCurl.cpp)
                target_compile_definitions(ResponseOwnershipMeasurement PRIVATE ROUTE4ME_RESPONSE_OWNERSHIP_COUNTS=1)
                target_link_libraries(ResponseOwnershipMeasurement PRIVATE route4me)
                target_link_options(ResponseOwnershipMeasurement PRIVATE "${curl_wrap_flags}"
                    "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape"
                    "LINKER:--wrap=_ZN4Json5ValueaSERKS0_,--wrap=_ZN4Json5ValueaSEOS0_")
            endif()

            add_executable(ClientReuseMeasurement ClientReuseMeasurement.cpp SimulatedCurl.cpp)
            add_executable(ClientReuseProfile EXCLUDE_FROM_ALL ClientReuseMeasurement.cpp SimulatedCurl.cpp)
            foreach(reuse_target IN ITEMS ClientReuseMeasurement ClientReuseProfile)
                target_link_libraries(${reuse_target} PRIVATE route4me)
                target_link_options(${reuse_target} PRIVATE "${curl_wrap_flags}"
                    "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            endforeach()
            target_compile_definitions(ClientReuseProfile PRIVATE ROUTE4ME_PROFILE_CLIENT_REUSE=1)
            add_test(NAME ClientReuseWorkloadTest COMMAND ClientReuseMeasurement check)

            foreach(measurement IN ITEMS RequestSetupTiming RequestSetupCounts)
                add_executable(${measurement} EXCLUDE_FROM_ALL RequestSetupMeasurement.cpp SimulatedCurl.cpp)
                target_link_libraries(${measurement} PRIVATE route4me)
                target_link_options(${measurement} PRIVATE "${curl_wrap_flags}"
                    "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            endforeach()
            target_compile_definitions(RequestSetupCounts PRIVATE ROUTE4ME_MEASURE_CURL_COUNTS=1)
            add_executable(RouteConstructionRequestTest RequestSetupMeasurement.cpp SimulatedCurl.cpp)
            target_link_libraries(RouteConstructionRequestTest PRIVATE route4me)
            target_link_options(RouteConstructionRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME RouteConstructionRequestTest COMMAND RouteConstructionRequestTest route-address-check)
            add_test(NAME RouteConstructionStatisticsTest COMMAND RouteConstructionRequestTest route-statistics-check)
            if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64|AMD64)$" AND CMAKE_SIZEOF_VOID_P EQUAL 8)
                set(optimization_body_wrap_flags
                    "LINKER:--wrap=curl_formfree,--wrap=_ZN4Json10FastWriter5writeB5cxx11ERKNS_5ValueE")
                add_executable(OptimizationBodyRequestTest OptimizationBodyRequestTest.cpp SimulatedCurl.cpp)
                target_link_libraries(OptimizationBodyRequestTest PRIVATE route4me)
                target_link_options(OptimizationBodyRequestTest PRIVATE "${curl_wrap_flags}"
                    "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape" "${optimization_body_wrap_flags}")
                add_test(NAME OptimizationBodyRequestTest COMMAND OptimizationBodyRequestTest)

                set(ROUTE4ME_ROUTE_ASSEMBLY_BASELINE_DIR "" CACHE PATH "Pinned SDK for optimization-body comparison")
                if(ROUTE4ME_ROUTE_ASSEMBLY_BASELINE_DIR)
                    add_library(RouteAssemblyBaselineSdk STATIC EXCLUDE_FROM_ALL
                        "${ROUTE4ME_ROUTE_ASSEMBLY_BASELINE_DIR}/src/route4me.cpp")
                    target_include_directories(RouteAssemblyBaselineSdk PUBLIC "${ROUTE4ME_ROUTE_ASSEMBLY_BASELINE_DIR}/include")
                    target_link_libraries(RouteAssemblyBaselineSdk PUBLIC CURL::libcurl JsonCpp::JsonCpp)
                    foreach(arm IN ITEMS Baseline Candidate ExistingConsumer)
                        if(arm STREQUAL "Baseline")
                            set(assembly_library RouteAssemblyBaselineSdk)
                        else()
                            set(assembly_library route4me)
                        endif()
                        foreach(fixture IN ITEMS RouteAssembly OptimizationBody)
                            if(fixture STREQUAL "RouteAssembly")
                                set(assembly_source RequestSetupMeasurement.cpp)
                            else()
                                set(assembly_source OptimizationBodyRequestTest.cpp)
                            endif()
                            add_executable(${fixture}${arm} EXCLUDE_FROM_ALL ${assembly_source} SimulatedCurl.cpp)
                            target_link_libraries(${fixture}${arm} PRIVATE ${assembly_library})
                            target_link_options(${fixture}${arm} PRIVATE "${curl_wrap_flags}"
                                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
                            if(fixture STREQUAL "OptimizationBody")
                                target_link_options(${fixture}${arm} PRIVATE "${optimization_body_wrap_flags}")
                                add_test(NAME ${fixture}${arm} COMMAND ${fixture}${arm})
                            else()
                                add_test(NAME ${fixture}${arm} COMMAND ${fixture}${arm} route-address-check)
                            endif()
                            if(arm STREQUAL "ExistingConsumer")
                                target_include_directories(${fixture}${arm} BEFORE PRIVATE
                                    "${ROUTE4ME_ROUTE_ASSEMBLY_BASELINE_DIR}/include")
                            endif()
                        endforeach()
                    endforeach()
                endif()
            endif()
            # The hosted x86-64 Linux build uses these Itanium C++ ABI symbols
            # for the ordinary throwing scalar and array allocation functions.
            if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64|AMD64)$" AND CMAKE_SIZEOF_VOID_P EQUAL 8)
                target_compile_definitions(RequestSetupCounts PRIVATE ROUTE4ME_COUNT_DIRECT_NEW=1)
                target_link_options(RequestSetupCounts PRIVATE "LINKER:--wrap=_Znwm,--wrap=_Znam")
            endif()
            target_link_options(RequestSetupCounts PRIVATE
                "LINKER:--wrap=curl_easy_init,--wrap=curl_easy_cleanup"
                "LINKER:--wrap=curl_slist_append,--wrap=curl_slist_free_all"
                "LINKER:--wrap=curl_mime_init,--wrap=curl_mime_addpart,--wrap=curl_mime_data,--wrap=curl_mime_free")

            set(ROUTE4ME_RESPONSE_PREFIX_DIR "" CACHE PATH "Historical SDK sources for callback and query probes")
            if(ROUTE4ME_RESPONSE_PREFIX_DIR)
                foreach(arm IN ITEMS Baseline Candidate)
                    foreach(probe IN ITEMS ResponsePrefix QueryCopy)
                        add_executable(${probe}${arm} EXCLUDE_FROM_ALL ${probe}Probe.cpp)
                        target_include_directories(${probe}${arm} PRIVATE "${ROUTE4ME_RESPONSE_PREFIX_DIR}/${arm}/src")
                        target_link_libraries(${probe}${arm} PRIVATE CURL::libcurl JsonCpp::JsonCpp)
                        target_compile_options(${probe}${arm} PRIVATE -ffunction-sections -fdata-sections
                            -Wno-deprecated-declarations)
                        target_link_options(${probe}${arm} PRIVATE "LINKER:--gc-sections,--as-needed")
                    endforeach()
                    target_compile_options(QueryCopy${arm} PRIVATE -g)
                endforeach()
                target_compile_definitions(ResponsePrefixBaseline PRIVATE ROUTE4ME_REALLOC_RESPONSE=1)
            endif()

            set(ROUTE4ME_BATCH_COPY_BASELINE_DIR "" CACHE PATH "Pinned source for the hosted batch-copy comparison")
            if(ROUTE4ME_BATCH_COPY_BASELINE_DIR)
                add_library(BatchCopyBaselineSdk STATIC EXCLUDE_FROM_ALL
                    "${ROUTE4ME_BATCH_COPY_BASELINE_DIR}/src/route4me.cpp")
                target_include_directories(BatchCopyBaselineSdk PUBLIC "${ROUTE4ME_BATCH_COPY_BASELINE_DIR}/include")
                target_link_libraries(BatchCopyBaselineSdk PUBLIC CURL::libcurl JsonCpp::JsonCpp)
                foreach(arm IN ITEMS Baseline Candidate)
                    add_executable(BatchCopy${arm} EXCLUDE_FROM_ALL BatchCopyMeasurement.cpp SimulatedCurl.cpp)
                    if(arm STREQUAL "Baseline")
                        target_link_libraries(BatchCopy${arm} PRIVATE BatchCopyBaselineSdk)
                    else()
                        target_link_libraries(BatchCopy${arm} PRIVATE route4me)
                    endif()
                    target_link_options(BatchCopy${arm} PRIVATE "${curl_wrap_flags}"
                        "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
                    add_executable(BatchIdCounts${arm} EXCLUDE_FROM_ALL BatchIdCopyCounts.cpp SimulatedCurl.cpp)
                    if(arm STREQUAL "Baseline")
                        target_link_libraries(BatchIdCounts${arm} PRIVATE BatchCopyBaselineSdk)
                    else()
                        target_link_libraries(BatchIdCounts${arm} PRIVATE route4me)
                    endif()
                    target_link_options(BatchIdCounts${arm} PRIVATE "${curl_wrap_flags}"
                        "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape,--wrap=_ZNK4Json5Value8asStringB5cxx11Ev")
                endforeach()
                foreach(consumer IN ITEMS Baseline ExistingConsumer)
                    add_executable(BatchCopy${consumer}Regression EXCLUDE_FROM_ALL
                        BatchOrderRequestTest.cpp SimulatedCurl.cpp)
                    target_include_directories(BatchCopy${consumer}Regression BEFORE PRIVATE
                        "${ROUTE4ME_BATCH_COPY_BASELINE_DIR}/include")
                    if(consumer STREQUAL "Baseline")
                        target_link_libraries(BatchCopy${consumer}Regression PRIVATE BatchCopyBaselineSdk)
                    else()
                        target_link_libraries(BatchCopy${consumer}Regression PRIVATE route4me)
                    endif()
                    target_link_options(BatchCopy${consumer}Regression PRIVATE "${curl_wrap_flags}"
                        "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
                    add_test(NAME BatchCopy${consumer}Regression COMMAND BatchCopy${consumer}Regression)
                endforeach()
            endif()

            foreach(request_test IN ITEMS
                    AvoidanceZoneRequestTest
                    AddressBookRequestTest
                    AddressBookOperationsRequestTest
                    AddressBookGroupRequestTest
                    AddressBarcodeRequestTest
                    AuthenticateUserInputTest
                    OptimizationRequestTest
                    RouteRetrievalTest
                    RouteNotesRequestTest
                    ActivityFeedRequestTest
                    TerritoryRequestTest
                    VehicleProfileRequestTest
                    VendorRequestTest
                    ScheduleRequestTest
                    TelematicsRequestTest
                    DeviceLicenseRequestTest
                    DestinationStatusRequestTest)
                add_executable(${request_test} ${request_test}.cpp CurlRequestCapture.cpp)
                target_link_libraries(${request_test} PRIVATE route4me)
                target_link_options(${request_test} PRIVATE "${curl_wrap_flags}")
                add_test(NAME ${request_test} COMMAND ${request_test})
            endforeach()
            target_link_options(VehicleProfileRequestTest PRIVATE "LINKER:--wrap=curl_easy_escape")
            target_link_options(AddressBookGroupRequestTest PRIVATE "LINKER:--wrap=curl_easy_escape")
            target_link_options(TelematicsRequestTest PRIVATE "LINKER:--wrap=curl_easy_escape")

            add_executable(UrlEncodingRequestTest UrlEncodingRequestTest.cpp CurlRequestCapture.cpp)
            target_link_libraries(UrlEncodingRequestTest PRIVATE route4me)
            target_link_options(UrlEncodingRequestTest PRIVATE "${curl_wrap_flags}" "LINKER:--wrap=curl_easy_escape")
            add_test(NAME UrlEncodingRequestTest COMMAND UrlEncodingRequestTest)

            add_executable(OptimizationOperationsRequestTest OptimizationOperationsRequestTest.cpp)
            target_link_libraries(OptimizationOperationsRequestTest PRIVATE route4me)
            target_link_options(OptimizationOperationsRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME OptimizationOperationsRequestTest COMMAND OptimizationOperationsRequestTest)

            add_executable(FileUploadRequestTest FileUploadRequestTest.cpp CurlRequestCapture.cpp)
            target_link_libraries(FileUploadRequestTest PRIVATE route4me)
            target_link_options(FileUploadRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_mime_name,--wrap=curl_mime_filedata")
            add_test(NAME FileUploadRequestTest COMMAND FileUploadRequestTest)

            add_executable(TeamFileUploadRequestTest TeamFileUploadRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(TeamFileUploadRequestTest PRIVATE route4me)
            target_link_options(TeamFileUploadRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape,--wrap=curl_mime_init,--wrap=curl_mime_name,--wrap=curl_mime_filedata,--wrap=curl_mime_data,--wrap=curl_mime_free")
            add_test(NAME TeamFileUploadRequestTest COMMAND TeamFileUploadRequestTest)

            add_executable(RequestLifetimeTest RequestLifetimeTest.cpp)
            target_link_libraries(RequestLifetimeTest PRIVATE route4me)
            target_link_options(RequestLifetimeTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_mime_free,--wrap=curl_slist_free_all")
            add_test(NAME RequestLifetimeTest COMMAND RequestLifetimeTest)

            add_executable(ResponseFailureLifetimeTest ResponseFailureLifetimeTest.cpp SimulatedCurl.cpp)
            target_link_libraries(ResponseFailureLifetimeTest PRIVATE route4me)
            target_link_options(ResponseFailureLifetimeTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape,--wrap=curl_slist_free_all")
            add_test(NAME ResponseFailureLifetimeTest COMMAND ResponseFailureLifetimeTest)

            add_executable(ResponseParsingCompatibilityTest ResponseParsingCompatibilityTest.cpp SimulatedCurl.cpp)
            target_link_libraries(ResponseParsingCompatibilityTest PRIVATE route4me)
            target_link_options(ResponseParsingCompatibilityTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME ResponseParsingCompatibilityTest COMMAND ResponseParsingCompatibilityTest)

            set(ROUTE4ME_RESPONSE_PARSING_BASELINE_DIR "" CACHE PATH
                "Pinned public SDK source for the hosted response-parsing comparison")
            if(ROUTE4ME_RESPONSE_PARSING_BASELINE_DIR)
                add_library(ResponseParsingBaselineSdk STATIC EXCLUDE_FROM_ALL
                    "${ROUTE4ME_RESPONSE_PARSING_BASELINE_DIR}/src/route4me.cpp")
                target_include_directories(ResponseParsingBaselineSdk PUBLIC
                    "${ROUTE4ME_RESPONSE_PARSING_BASELINE_DIR}/include")
                target_link_libraries(ResponseParsingBaselineSdk PUBLIC CURL::libcurl JsonCpp::JsonCpp)
                add_executable(ResponseMemoryBaseline EXCLUDE_FROM_ALL ResponseMemoryMeasurement.cpp SimulatedCurl.cpp)
                target_link_libraries(ResponseMemoryBaseline PRIVATE ResponseParsingBaselineSdk)
                target_link_options(ResponseMemoryBaseline PRIVATE "${curl_wrap_flags}"
                    "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")

                # Compile this consumer once with the pinned headers. Neither
                # SDK target propagates current headers into this object target.
                add_library(ResponseParsingOldConsumer OBJECT ResponseParsingCompatibilityTest.cpp)
                target_include_directories(ResponseParsingOldConsumer PRIVATE
                    "${ROUTE4ME_RESPONSE_PARSING_BASELINE_DIR}/include")
                target_link_libraries(ResponseParsingOldConsumer PRIVATE CURL::libcurl JsonCpp::JsonCpp)
                foreach(arm IN ITEMS Baseline ExistingConsumer)
                    add_executable(ResponseParsing${arm}Test EXCLUDE_FROM_ALL
                        $<TARGET_OBJECTS:ResponseParsingOldConsumer> SimulatedCurl.cpp)
                    if(arm STREQUAL "Baseline")
                        target_link_libraries(ResponseParsing${arm}Test PRIVATE ResponseParsingBaselineSdk)
                    else()
                        target_link_libraries(ResponseParsing${arm}Test PRIVATE route4me)
                    endif()
                    target_link_options(ResponseParsing${arm}Test PRIVATE "${curl_wrap_flags}"
                        "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
                    add_test(NAME ResponseParsing${arm}Test COMMAND ResponseParsing${arm}Test)
                endforeach()
            endif()

            add_executable(AddressBookV5RequestTest AddressBookV5RequestTest.cpp)
            target_link_libraries(AddressBookV5RequestTest PRIVATE route4me)
            target_link_options(AddressBookV5RequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME AddressBookV5RequestTest COMMAND AddressBookV5RequestTest)

            add_executable(OAActivityFeedRequestTest OAActivityFeedRequestTest.cpp)
            target_link_libraries(OAActivityFeedRequestTest PRIVATE route4me)
            target_link_options(OAActivityFeedRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME OAActivityFeedRequestTest COMMAND OAActivityFeedRequestTest)

            add_executable(GPSTrackingRequestTest GPSTrackingRequestTest.cpp)
            target_link_libraries(GPSTrackingRequestTest PRIVATE route4me)
            target_link_options(GPSTrackingRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME GPSTrackingRequestTest COMMAND GPSTrackingRequestTest)

            add_executable(DeviceGPSHistoryRequestTest DeviceGPSHistoryRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(DeviceGPSHistoryRequestTest PRIVATE route4me)
            target_link_options(DeviceGPSHistoryRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME DeviceGPSHistoryRequestTest COMMAND DeviceGPSHistoryRequestTest)

            add_executable(AssetRouteLookupRequestTest AssetRouteLookupRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(AssetRouteLookupRequestTest PRIVATE route4me)
            target_link_options(AssetRouteLookupRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME AssetRouteLookupRequestTest COMMAND AssetRouteLookupRequestTest)

            add_executable(AddressBookGroupV4RequestTest AddressBookGroupV4RequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(AddressBookGroupV4RequestTest PRIVATE route4me)
            target_link_options(AddressBookGroupV4RequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME AddressBookGroupV4RequestTest COMMAND AddressBookGroupV4RequestTest)

            add_executable(AddressBookMemberRequestTest AddressBookMemberRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(AddressBookMemberRequestTest PRIVATE route4me)
            target_link_options(AddressBookMemberRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME AddressBookMemberRequestTest COMMAND AddressBookMemberRequestTest)

            add_executable(AddressBookExportRequestTest AddressBookExportRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(AddressBookExportRequestTest PRIVATE route4me)
            target_link_options(AddressBookExportRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME AddressBookExportRequestTest COMMAND AddressBookExportRequestTest)

            add_executable(AccountProfileRequestTest AccountProfileRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(AccountProfileRequestTest PRIVATE route4me)
            target_link_options(AccountProfileRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME AccountProfileRequestTest COMMAND AccountProfileRequestTest)

            add_executable(AccountGeofenceSettingsRequestTest AccountGeofenceSettingsRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(AccountGeofenceSettingsRequestTest PRIVATE route4me)
            target_link_options(AccountGeofenceSettingsRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape,--wrap=curl_mime_init,--wrap=curl_mime_name,--wrap=curl_mime_data")
            add_test(NAME AccountGeofenceSettingsRequestTest COMMAND AccountGeofenceSettingsRequestTest)

            add_executable(OAUserDeactivationRequestTest OAUserDeactivationRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(OAUserDeactivationRequestTest PRIVATE route4me)
            target_link_options(OAUserDeactivationRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME OAUserDeactivationRequestTest COMMAND OAUserDeactivationRequestTest)

            add_executable(UserLicensePurchaseRequestTest UserLicensePurchaseRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(UserLicensePurchaseRequestTest PRIVATE route4me)
            target_link_options(UserLicensePurchaseRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME UserLicensePurchaseRequestTest COMMAND UserLicensePurchaseRequestTest)

            add_executable(OAConnectionReadsRequestTest OAConnectionReadsRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(OAConnectionReadsRequestTest PRIVATE route4me)
            target_link_options(OAConnectionReadsRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME OAConnectionReadsRequestTest COMMAND OAConnectionReadsRequestTest)

            add_executable(OAApiKeyRequestTest OAApiKeyRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(OAApiKeyRequestTest PRIVATE route4me)
            target_link_options(OAApiKeyRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME OAApiKeyRequestTest COMMAND OAApiKeyRequestTest)

            add_executable(OAStatisticsRequestTest OAStatisticsRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(OAStatisticsRequestTest PRIVATE route4me)
            target_link_options(OAStatisticsRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME OAStatisticsRequestTest COMMAND OAStatisticsRequestTest)

            add_executable(OAUserDirectoriesRequestTest OAUserDirectoriesRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(OAUserDirectoriesRequestTest PRIVATE route4me)
            target_link_options(OAUserDirectoriesRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME OAUserDirectoriesRequestTest COMMAND OAUserDirectoriesRequestTest)

            add_executable(OAStopDetectionRequestTest OAStopDetectionRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(OAStopDetectionRequestTest PRIVATE route4me)
            target_link_options(OAStopDetectionRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME OAStopDetectionRequestTest COMMAND OAStopDetectionRequestTest)

            add_executable(OAMemberDeviceReadsRequestTest OAMemberDeviceReadsRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(OAMemberDeviceReadsRequestTest PRIVATE route4me)
            target_link_options(OAMemberDeviceReadsRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME OAMemberDeviceReadsRequestTest COMMAND OAMemberDeviceReadsRequestTest)

            add_executable(OAAnalysisDownloadsRequestTest OAAnalysisDownloadsRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(OAAnalysisDownloadsRequestTest PRIVATE route4me)
            target_link_options(OAAnalysisDownloadsRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME OAAnalysisDownloadsRequestTest COMMAND OAAnalysisDownloadsRequestTest)

            add_executable(OAReportSettingsRequestTest OAReportSettingsRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(OAReportSettingsRequestTest PRIVATE route4me)
            target_link_options(OAReportSettingsRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME OAReportSettingsRequestTest COMMAND OAReportSettingsRequestTest)

            add_executable(OAAccountDrawRequestTest OAAccountDrawRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(OAAccountDrawRequestTest PRIVATE route4me)
            target_link_options(OAAccountDrawRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape,--wrap=curl_mime_name,--wrap=curl_mime_data")
            add_test(NAME OAAccountDrawRequestTest COMMAND OAAccountDrawRequestTest)

            add_executable(OASystemAlgosRequestTest OASystemAlgosRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(OASystemAlgosRequestTest PRIVATE route4me)
            target_link_options(OASystemAlgosRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME OASystemAlgosRequestTest COMMAND OASystemAlgosRequestTest)

            add_executable(OAUserVendorRequestTest OAUserVendorRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(OAUserVendorRequestTest PRIVATE route4me)
            target_link_options(OAUserVendorRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME OAUserVendorRequestTest COMMAND OAUserVendorRequestTest)

            add_executable(OADepotRequestTest OADepotRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(OADepotRequestTest PRIVATE route4me)
            target_link_options(OADepotRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME OADepotRequestTest COMMAND OADepotRequestTest)

            add_executable(OAAnalysisReadsRequestTest OAAnalysisReadsRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(OAAnalysisReadsRequestTest PRIVATE route4me)
            target_link_options(OAAnalysisReadsRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME OAAnalysisReadsRequestTest COMMAND OAAnalysisReadsRequestTest)

            add_executable(DepotTerritoryRequestTest DepotTerritoryRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(DepotTerritoryRequestTest PRIVATE route4me)
            target_link_options(DepotTerritoryRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME DepotTerritoryRequestTest COMMAND DepotTerritoryRequestTest)

            add_executable(OARouteDataRequestTest OARouteDataRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(OARouteDataRequestTest PRIVATE route4me)
            target_link_options(OARouteDataRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME OARouteDataRequestTest COMMAND OARouteDataRequestTest)

            add_executable(OADetectedRouteRequestTest OADetectedRouteRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(OADetectedRouteRequestTest PRIVATE route4me)
            target_link_options(OADetectedRouteRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME OADetectedRouteRequestTest COMMAND OADetectedRouteRequestTest)

            add_executable(LocationCustomerListRequestTest LocationCustomerListRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(LocationCustomerListRequestTest PRIVATE route4me)
            target_link_options(LocationCustomerListRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME LocationCustomerListRequestTest COMMAND LocationCustomerListRequestTest)

            add_executable(LocationReadRequestTest LocationReadRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(LocationReadRequestTest PRIVATE route4me)
            target_link_options(LocationReadRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME LocationReadRequestTest COMMAND LocationReadRequestTest)

            add_executable(LocationExportRequestTest LocationExportRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(LocationExportRequestTest PRIVATE route4me)
            target_link_options(LocationExportRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME LocationExportRequestTest COMMAND LocationExportRequestTest)

            add_executable(CustomerRequestTest CustomerRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(CustomerRequestTest PRIVATE route4me)
            target_link_options(CustomerRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME CustomerRequestTest COMMAND CustomerRequestTest)

            add_executable(DriverReviewRequestTest DriverReviewRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(DriverReviewRequestTest PRIVATE route4me)
            target_link_options(DriverReviewRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME DriverReviewRequestTest COMMAND DriverReviewRequestTest)

            add_executable(LocationTypeRequestTest LocationTypeRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(LocationTypeRequestTest PRIVATE route4me)
            target_link_options(LocationTypeRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME LocationTypeRequestTest COMMAND LocationTypeRequestTest)

            add_executable(TelematicsErrorsRequestTest TelematicsErrorsRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(TelematicsErrorsRequestTest PRIVATE route4me)
            target_link_options(TelematicsErrorsRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME TelematicsErrorsRequestTest COMMAND TelematicsErrorsRequestTest)

            add_executable(TelematicsGatewayRequestTest TelematicsGatewayRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(TelematicsGatewayRequestTest PRIVATE route4me)
            target_link_options(TelematicsGatewayRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME TelematicsGatewayRequestTest COMMAND TelematicsGatewayRequestTest)

            add_executable(OAParticipantVendorRequestTest OAParticipantVendorRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(OAParticipantVendorRequestTest PRIVATE route4me)
            target_link_options(OAParticipantVendorRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME OAParticipantVendorRequestTest COMMAND OAParticipantVendorRequestTest)

            add_executable(OALoginRegistrationRequestTest OALoginRegistrationRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(OALoginRegistrationRequestTest PRIVATE route4me)
            target_link_options(OALoginRegistrationRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME OALoginRegistrationRequestTest COMMAND OALoginRegistrationRequestTest)

            add_executable(FacilityRequestTest FacilityRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(FacilityRequestTest PRIVATE route4me)
            target_link_options(FacilityRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME FacilityRequestTest COMMAND FacilityRequestTest)

            add_executable(OptimizationProfileRequestTest OptimizationProfileRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(OptimizationProfileRequestTest PRIVATE route4me)
            target_link_options(OptimizationProfileRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME OptimizationProfileRequestTest COMMAND OptimizationProfileRequestTest)

            add_executable(OAParticipantConnectionWritesRequestTest OAParticipantConnectionWritesRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(OAParticipantConnectionWritesRequestTest PRIVATE route4me)
            target_link_options(OAParticipantConnectionWritesRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME OAParticipantConnectionWritesRequestTest COMMAND OAParticipantConnectionWritesRequestTest)

            add_executable(PodWorkflowRequestTest PodWorkflowRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(PodWorkflowRequestTest PRIVATE route4me)
            target_link_options(PodWorkflowRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME PodWorkflowRequestTest COMMAND PodWorkflowRequestTest)

            add_executable(OrderCustomFieldRequestTest OrderCustomFieldRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(OrderCustomFieldRequestTest PRIVATE route4me)
            target_link_options(OrderCustomFieldRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME OrderCustomFieldRequestTest COMMAND OrderCustomFieldRequestTest)

            add_executable(VehicleCapacityProfileRequestTest VehicleCapacityProfileRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(VehicleCapacityProfileRequestTest PRIVATE route4me)
            target_link_options(VehicleCapacityProfileRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME VehicleCapacityProfileRequestTest COMMAND VehicleCapacityProfileRequestTest)

            add_executable(TeamUserRequestTest TeamUserRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(TeamUserRequestTest PRIVATE route4me)
            target_link_options(TeamUserRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME TeamUserRequestTest COMMAND TeamUserRequestTest)

            add_executable(CustomNoteTypesRequestTest CustomNoteTypesRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(CustomNoteTypesRequestTest PRIVATE route4me)
            target_link_options(CustomNoteTypesRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME CustomNoteTypesRequestTest COMMAND CustomNoteTypesRequestTest)

            add_executable(NotesV5RequestTest NotesV5RequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(NotesV5RequestTest PRIVATE route4me)
            target_link_options(NotesV5RequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME NotesV5RequestTest COMMAND NotesV5RequestTest)

            add_executable(DriverSkillsRequestTest DriverSkillsRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(DriverSkillsRequestTest PRIVATE route4me)
            target_link_options(DriverSkillsRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME DriverSkillsRequestTest COMMAND DriverSkillsRequestTest)

            add_executable(BulkTeamUserRequestTest BulkTeamUserRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(BulkTeamUserRequestTest PRIVATE route4me)
            target_link_options(BulkTeamUserRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME BulkTeamUserRequestTest COMMAND BulkTeamUserRequestTest)

            add_executable(RegistrationRequestTest RegistrationRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(RegistrationRequestTest PRIVATE route4me)
            target_link_options(RegistrationRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME RegistrationRequestTest COMMAND RegistrationRequestTest)

            add_executable(OrdersV5RequestTest OrdersV5RequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(OrdersV5RequestTest PRIVATE route4me)
            target_link_options(OrdersV5RequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME OrdersV5RequestTest COMMAND OrdersV5RequestTest)

            add_executable(OrderFilteringRequestTest OrderFilteringRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(OrderFilteringRequestTest PRIVATE route4me)
            target_link_options(OrderFilteringRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME OrderFilteringRequestTest COMMAND OrderFilteringRequestTest)

            add_executable(BatchOrderRequestTest BatchOrderRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(BatchOrderRequestTest PRIVATE route4me)
            target_link_options(BatchOrderRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME BatchOrderRequestTest COMMAND BatchOrderRequestTest)

            add_executable(VehicleLifecycleRequestTest VehicleLifecycleRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(VehicleLifecycleRequestTest PRIVATE route4me)
            target_link_options(VehicleLifecycleRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME VehicleLifecycleRequestTest COMMAND VehicleLifecycleRequestTest)

            add_executable(VehiclesV5RequestTest VehiclesV5RequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(VehiclesV5RequestTest PRIVATE route4me)
            target_link_options(VehiclesV5RequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME VehiclesV5RequestTest COMMAND VehiclesV5RequestTest)

            add_executable(VehicleAssignmentRequestTest VehicleAssignmentRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(VehicleAssignmentRequestTest PRIVATE route4me)
            target_link_options(VehicleAssignmentRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME VehicleAssignmentRequestTest COMMAND VehicleAssignmentRequestTest)

            add_executable(VehicleTrackingRequestTest VehicleTrackingRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(VehicleTrackingRequestTest PRIVATE route4me)
            target_link_options(VehicleTrackingRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME VehicleTrackingRequestTest COMMAND VehicleTrackingRequestTest)

            add_executable(LatestVehicleLocationsRequestTest LatestVehicleLocationsRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(LatestVehicleLocationsRequestTest PRIVATE route4me)
            target_link_options(LatestVehicleLocationsRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME LatestVehicleLocationsRequestTest COMMAND LatestVehicleLocationsRequestTest)

            add_executable(RouteOperationsRequestTest RouteOperationsRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(RouteOperationsRequestTest PRIVATE route4me)
            target_link_options(RouteOperationsRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME RouteOperationsRequestTest COMMAND RouteOperationsRequestTest)

            add_executable(DestinationFormRequestTest DestinationFormRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(DestinationFormRequestTest PRIVATE route4me)
            target_link_options(DestinationFormRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape,--wrap=curl_mime_init,--wrap=curl_mime_name,--wrap=curl_mime_data,--wrap=curl_mime_free")
            add_test(NAME DestinationFormRequestTest COMMAND DestinationFormRequestTest)

            add_executable(DepotSimulationRequestTest DepotSimulationRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(DepotSimulationRequestTest PRIVATE route4me)
            target_link_options(DepotSimulationRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape,--wrap=curl_mime_init,--wrap=curl_mime_name,--wrap=curl_mime_data,--wrap=curl_mime_filedata,--wrap=curl_mime_free")
            add_test(NAME DepotSimulationRequestTest COMMAND DepotSimulationRequestTest)

            add_executable(SingleAddressGeocodingRequestTest SingleAddressGeocodingRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(SingleAddressGeocodingRequestTest PRIVATE route4me)
            target_link_options(SingleAddressGeocodingRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME SingleAddressGeocodingRequestTest COMMAND SingleAddressGeocodingRequestTest)

            add_executable(SaveGeocodedRequestTest SaveGeocodedRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(SaveGeocodedRequestTest PRIVATE route4me)
            target_link_options(SaveGeocodedRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME SaveGeocodedRequestTest COMMAND SaveGeocodedRequestTest)

            add_executable(DepotServiceRequestTest DepotServiceRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(DepotServiceRequestTest PRIVATE route4me)
            target_link_options(DepotServiceRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME DepotServiceRequestTest COMMAND DepotServiceRequestTest)

            add_executable(DestinationStatusVariantsRequestTest DestinationStatusVariantsRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(DestinationStatusVariantsRequestTest PRIVATE route4me)
            target_link_options(DestinationStatusVariantsRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME DestinationStatusVariantsRequestTest COMMAND DestinationStatusVariantsRequestTest)

            add_executable(RouteStatusV5RequestTest RouteStatusV5RequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(RouteStatusV5RequestTest PRIVATE route4me)
            target_link_options(RouteStatusV5RequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME RouteStatusV5RequestTest COMMAND RouteStatusV5RequestTest)

            add_executable(RouteStopStatusRequestTest RouteStopStatusRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(RouteStopStatusRequestTest PRIVATE route4me)
            target_link_options(RouteStopStatusRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME RouteStopStatusRequestTest COMMAND RouteStopStatusRequestTest)

            add_executable(RecurringScheduleRequestTest RecurringScheduleRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(RecurringScheduleRequestTest PRIVATE route4me)
            target_link_options(RecurringScheduleRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME RecurringScheduleRequestTest COMMAND RecurringScheduleRequestTest)

            add_executable(MasterRouteScheduleRequestTest MasterRouteScheduleRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(MasterRouteScheduleRequestTest PRIVATE route4me)
            target_link_options(MasterRouteScheduleRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME MasterRouteScheduleRequestTest COMMAND MasterRouteScheduleRequestTest)

            add_executable(LegacyRouteFormRequestTest LegacyRouteFormRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(LegacyRouteFormRequestTest PRIVATE route4me)
            target_link_options(LegacyRouteFormRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME LegacyRouteFormRequestTest COMMAND LegacyRouteFormRequestTest)

            add_executable(RouteExportRequestTest RouteExportRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(RouteExportRequestTest PRIVATE route4me)
            target_link_options(RouteExportRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME RouteExportRequestTest COMMAND RouteExportRequestTest)

            add_executable(RouteListV5RequestTest RouteListV5RequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(RouteListV5RequestTest PRIVATE route4me)
            target_link_options(RouteListV5RequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME RouteListV5RequestTest COMMAND RouteListV5RequestTest)

            add_executable(RouteFilterLookupRequestTest RouteFilterLookupRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(RouteFilterLookupRequestTest PRIVATE route4me)
            target_link_options(RouteFilterLookupRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME RouteFilterLookupRequestTest COMMAND RouteFilterLookupRequestTest)

            add_executable(RouteListingEndpointsRequestTest RouteListingEndpointsRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(RouteListingEndpointsRequestTest PRIVATE route4me)
            target_link_options(RouteListingEndpointsRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME RouteListingEndpointsRequestTest COMMAND RouteListingEndpointsRequestTest)

            add_executable(RouteDestinationWriteRequestTest RouteDestinationWriteRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(RouteDestinationWriteRequestTest PRIVATE route4me)
            target_link_options(RouteDestinationWriteRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME RouteDestinationWriteRequestTest COMMAND RouteDestinationWriteRequestTest)

            add_executable(RouteAddressMoveRequestTest RouteAddressMoveRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(RouteAddressMoveRequestTest PRIVATE route4me)
            target_link_options(RouteAddressMoveRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME RouteAddressMoveRequestTest COMMAND RouteAddressMoveRequestTest)

            add_executable(RouteCustomDataRequestTest RouteCustomDataRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(RouteCustomDataRequestTest PRIVATE route4me)
            target_link_options(RouteCustomDataRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME RouteCustomDataRequestTest COMMAND RouteCustomDataRequestTest)

            add_executable(RouteDestinationQueryRequestTest RouteDestinationQueryRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(RouteDestinationQueryRequestTest PRIVATE route4me)
            target_link_options(RouteDestinationQueryRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME RouteDestinationQueryRequestTest COMMAND RouteDestinationQueryRequestTest)

            add_executable(RouteBreakRequestTest RouteBreakRequestTest.cpp SimulatedCurl.cpp)
            target_link_libraries(RouteBreakRequestTest PRIVATE route4me)
            target_link_options(RouteBreakRequestTest PRIVATE "${curl_wrap_flags}"
                "LINKER:--wrap=curl_easy_getinfo,--wrap=curl_easy_escape")
            add_test(NAME RouteBreakRequestTest COMMAND RouteBreakRequestTest)
        endif()
    endif()
endif()

if(ROUTE4ME_COMPATIBILITY_INCLUDE_DIR AND NOT TARGET ExistingConsumerCompatibilityTest)
    message(FATAL_ERROR "The requested compatibility check requires Linux offline tests with linker wrapping")
endif()

if(NOT ROUTE4ME_BUILD_EXAMPLES)
    return()
endif()

ADD_EXECUTABLE(RouteManifest RouteManifest.cpp)
TARGET_LINK_LIBRARIES(RouteManifest route4me)

ADD_EXECUTABLE(GetAddressBookGroups GetAddressBookGroups.cpp)
TARGET_LINK_LIBRARIES(GetAddressBookGroups route4me)

ADD_EXECUTABLE(GetRoute GetRoute.cpp)
TARGET_LINK_LIBRARIES(GetRoute route4me)

ADD_EXECUTABLE(DuplicateRoute DuplicateRoute.cpp)
TARGET_LINK_LIBRARIES(DuplicateRoute route4me)

ADD_EXECUTABLE(GetRouteByPoints GetRouteByPoints.cpp)
TARGET_LINK_LIBRARIES(GetRouteByPoints route4me)

ADD_EXECUTABLE(GetRouteByDirections GetRouteByDirections.cpp)
TARGET_LINK_LIBRARIES(GetRouteByDirections route4me)

ADD_EXECUTABLE(GetRouteByText GetRouteByText.cpp)
TARGET_LINK_LIBRARIES(GetRouteByText route4me)

ADD_EXECUTABLE(UpdateRoute UpdateRoute.cpp)
TARGET_LINK_LIBRARIES(UpdateRoute route4me)

add_executable(RouteOperations RouteOperations.cpp)
target_link_libraries(RouteOperations PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME RouteOperationsUsage COMMAND RouteOperations)
    set_tests_properties(RouteOperationsUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: RouteOperations ")
endif()

add_executable(DestinationForms DestinationForms.cpp)
target_link_libraries(DestinationForms PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME DestinationFormsUsage COMMAND DestinationForms)
    set_tests_properties(DestinationFormsUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: DestinationForms ")
endif()

ADD_EXECUTABLE(RouteDestinations RouteDestinations.cpp)
TARGET_LINK_LIBRARIES(RouteDestinations route4me)

ADD_EXECUTABLE(DestinationStatus DestinationStatus.cpp)
TARGET_LINK_LIBRARIES(DestinationStatus route4me)
if(BUILD_TESTING)
    add_test(NAME DestinationStatusUsage COMMAND DestinationStatus)
    set_tests_properties(DestinationStatusUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: DestinationStatus")
endif()

ADD_EXECUTABLE(AddressBook AddressBook.cpp)
TARGET_LINK_LIBRARIES(AddressBook route4me)

add_executable(DestinationStatusVariants DestinationStatusVariants.cpp)
target_link_libraries(DestinationStatusVariants PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME DestinationStatusVariantsUsage COMMAND DestinationStatusVariants)
    set_tests_properties(DestinationStatusVariantsUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: DestinationStatusVariants ")
endif()

ADD_EXECUTABLE(AddressBookOperations AddressBookOperations.cpp)
TARGET_LINK_LIBRARIES(AddressBookOperations route4me)

ADD_EXECUTABLE(AddressBookV5 AddressBookV5.cpp)
TARGET_LINK_LIBRARIES(AddressBookV5 route4me)
if(BUILD_TESTING)
    add_test(NAME AddressBookV5Usage COMMAND AddressBookV5)
    set_tests_properties(AddressBookV5Usage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: AddressBookV5 ")
endif()

add_executable(DepotUpdate DepotUpdate.cpp)
target_link_libraries(DepotUpdate PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME DepotUpdateUsage COMMAND DepotUpdate)
    set_tests_properties(DepotUpdateUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: DepotUpdate")
endif()

add_executable(DepotSimulation DepotSimulation.cpp)
target_link_libraries(DepotSimulation PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME DepotSimulationUsage COMMAND DepotSimulation)
    set_tests_properties(DepotSimulationUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: DepotSimulation")
endif()

add_executable(AccountProfile AccountProfile.cpp)
target_link_libraries(AccountProfile PRIVATE route4me)
add_executable(AccountGeofenceSettings AccountGeofenceSettings.cpp)
target_link_libraries(AccountGeofenceSettings PRIVATE route4me)
add_executable(MemberReads MemberReads.cpp)
target_link_libraries(MemberReads PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME AccountGeofenceSettingsUsage COMMAND AccountGeofenceSettings)
    set_tests_properties(AccountGeofenceSettingsUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: AccountGeofenceSettings set")
    add_test(NAME AccountProfileUsage COMMAND AccountProfile)
    set_tests_properties(AccountProfileUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: AccountProfile")
    add_test(NAME MemberReadsUsage COMMAND MemberReads)
    set_tests_properties(MemberReadsUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: MemberReads")
endif()

add_executable(Facilities Facilities.cpp)
target_link_libraries(Facilities PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME FacilitiesUsage COMMAND Facilities)
    set_tests_properties(FacilitiesUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: Facilities ")
endif()

add_executable(OptimizationProfiles OptimizationProfiles.cpp)
target_link_libraries(OptimizationProfiles PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME OptimizationProfilesUsage COMMAND OptimizationProfiles)
    set_tests_properties(OptimizationProfilesUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: OptimizationProfiles ")
endif()

add_executable(PodWorkflows PodWorkflows.cpp)
target_link_libraries(PodWorkflows PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME PodWorkflowsUsage COMMAND PodWorkflows)
    set_tests_properties(PodWorkflowsUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: PodWorkflows ")
endif()

add_executable(LocationTypes LocationTypes.cpp)
target_link_libraries(LocationTypes PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME LocationTypesUsage COMMAND LocationTypes)
    set_tests_properties(LocationTypesUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: LocationTypes ")
endif()

add_executable(LocationCustomerLists LocationCustomerLists.cpp)
target_link_libraries(LocationCustomerLists PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME LocationCustomerListsUsage COMMAND LocationCustomerLists)
    set_tests_properties(LocationCustomerListsUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: LocationCustomerLists ")
endif()

add_executable(LocationReads LocationReads.cpp)
target_link_libraries(LocationReads PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME LocationReadsUsage COMMAND LocationReads)
    set_tests_properties(LocationReadsUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: LocationReads ")
endif()

add_executable(CustomersV5 CustomersV5.cpp)
target_link_libraries(CustomersV5 PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME CustomersV5Usage COMMAND CustomersV5)
    set_tests_properties(CustomersV5Usage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: CustomersV5 ")
endif()

add_executable(DriverReviewsV5 DriverReviewsV5.cpp)
target_link_libraries(DriverReviewsV5 PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME DriverReviewsV5Usage COMMAND DriverReviewsV5)
    set_tests_properties(DriverReviewsV5Usage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: DriverReviewsV5 ")
endif()

add_executable(AddressBookExports AddressBookExports.cpp)
target_link_libraries(AddressBookExports PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME AddressBookExportsUsage COMMAND AddressBookExports)
    set_tests_properties(AddressBookExportsUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: AddressBookExports ")
endif()

add_executable(OAParticipantConnectionWrites OAParticipantConnectionWrites.cpp)
target_link_libraries(OAParticipantConnectionWrites PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME OAParticipantConnectionWritesUsage COMMAND OAParticipantConnectionWrites)
    set_tests_properties(OAParticipantConnectionWritesUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: OAParticipantConnectionWrites ")
endif()

ADD_EXECUTABLE(Notes Notes.cpp)
TARGET_LINK_LIBRARIES(Notes route4me)

ADD_EXECUTABLE(AddressBarcodes AddressBarcodes.cpp)
TARGET_LINK_LIBRARIES(AddressBarcodes route4me)

ADD_EXECUTABLE(Users Users.cpp)
TARGET_LINK_LIBRARIES(Users route4me)

ADD_EXECUTABLE(Orders Orders.cpp)
TARGET_LINK_LIBRARIES(Orders route4me)

add_executable(OrderCustomFields OrderCustomFields.cpp)
target_link_libraries(OrderCustomFields PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME OrderCustomFieldsUsage COMMAND OrderCustomFields)
    set_tests_properties(OrderCustomFieldsUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: OrderCustomFields ")
endif()

foreach(order_example IN ITEMS GetOrderById UpdateOrder)
    add_executable(${order_example} ${order_example}.cpp)
    target_link_libraries(${order_example} PRIVATE route4me)
    if(BUILD_TESTING)
        add_test(NAME ${order_example}Usage COMMAND ${order_example})
        set_tests_properties(${order_example}Usage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: ${order_example} ")
    endif()
endforeach()

ADD_EXECUTABLE(GetOrders GetOrdersByDate.cpp)
TARGET_LINK_LIBRARIES(GetOrders route4me)

ADD_EXECUTABLE(GetCustomOrders GetCustomOrders.cpp)
TARGET_LINK_LIBRARIES(GetCustomOrders route4me)

ADD_EXECUTABLE(GetOrdersQuery GetOrdersQuery.cpp)
TARGET_LINK_LIBRARIES(GetOrdersQuery route4me)

ADD_EXECUTABLE(AddOrder AddOrder.cpp)
TARGET_LINK_LIBRARIES(AddOrder route4me)

ADD_EXECUTABLE(TeamActivities TeamActivities.cpp)
TARGET_LINK_LIBRARIES(TeamActivities route4me)

ADD_EXECUTABLE(LogActivities LogActivities.cpp)
TARGET_LINK_LIBRARIES(LogActivities route4me)

ADD_EXECUTABLE(Activities Activities.cpp)
TARGET_LINK_LIBRARIES(Activities route4me)

ADD_EXECUTABLE(ActivityFeed ActivityFeed.cpp)
TARGET_LINK_LIBRARIES(ActivityFeed route4me)

ADD_EXECUTABLE(OAActivityFeed OAActivityFeed.cpp)
TARGET_LINK_LIBRARIES(OAActivityFeed route4me)
if(BUILD_TESTING)
    add_test(NAME OAActivityFeedUsage COMMAND OAActivityFeed)
    set_tests_properties(OAActivityFeedUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: OAActivityFeed")
endif()

add_executable(OAConnectionReads OAConnectionReads.cpp)
target_link_libraries(OAConnectionReads PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME OAConnectionReadsUsage COMMAND OAConnectionReads)
    set_tests_properties(OAConnectionReadsUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: OAConnectionReads")
endif()

ADD_EXECUTABLE(RouteSchedules RouteSchedules.cpp)
TARGET_LINK_LIBRARIES(RouteSchedules route4me)

add_executable(MasterRouteSchedules MasterRouteSchedules.cpp)
target_link_libraries(MasterRouteSchedules PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME MasterRouteSchedulesUsage COMMAND MasterRouteSchedules)
    set_tests_properties(MasterRouteSchedulesUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: MasterRouteSchedules ")
endif()

add_executable(RecurringScheduleOperations RecurringScheduleOperations.cpp)
target_link_libraries(RecurringScheduleOperations PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME RecurringScheduleOperationsUsage COMMAND RecurringScheduleOperations)
    set_tests_properties(RecurringScheduleOperationsUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: RecurringScheduleOperations ")
endif()

ADD_EXECUTABLE(Zones AvoidanceZones.cpp)
TARGET_LINK_LIBRARIES(Zones route4me)

ADD_EXECUTABLE(ListAvoidanceZones ListAvoidanceZones.cpp)
TARGET_LINK_LIBRARIES(ListAvoidanceZones route4me)

ADD_EXECUTABLE(Territory Territory.cpp)
TARGET_LINK_LIBRARIES(Territory route4me)

ADD_EXECUTABLE(TerritoryOperations TerritoryOperations.cpp)
TARGET_LINK_LIBRARIES(TerritoryOperations route4me)

ADD_EXECUTABLE(GetAllRoutes GetMultipleRoutes.cpp)
TARGET_LINK_LIBRARIES(GetAllRoutes route4me)

add_executable(LegacyRouteForms LegacyRouteForms.cpp)
target_link_libraries(LegacyRouteForms PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME LegacyRouteFormsUsage COMMAND LegacyRouteForms)
    set_tests_properties(LegacyRouteFormsUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: LegacyRouteForms ")
endif()

add_executable(RouteExport RouteExport.cpp)
target_link_libraries(RouteExport PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME RouteExportUsage COMMAND RouteExport)
    set_tests_properties(RouteExportUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: RouteExport")
endif()

add_executable(RouteListsV5 RouteListsV5.cpp)
target_link_libraries(RouteListsV5 PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME RouteListsV5Usage COMMAND RouteListsV5)
    set_tests_properties(RouteListsV5Usage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: RouteListsV5 ")
endif()

add_executable(RouteFilterLookup RouteFilterLookup.cpp)
target_link_libraries(RouteFilterLookup PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME RouteFilterLookupUsage COMMAND RouteFilterLookup)
    set_tests_properties(RouteFilterLookupUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: RouteFilterLookup ")
endif()

add_executable(RouteListingEndpoints RouteListingEndpoints.cpp)
target_link_libraries(RouteListingEndpoints PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME RouteListingEndpointsUsage COMMAND RouteListingEndpoints)
    set_tests_properties(RouteListingEndpointsUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: RouteListingEndpoints ")
endif()

add_executable(RouteDestinationWrites RouteDestinationWrites.cpp)
target_link_libraries(RouteDestinationWrites PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME RouteDestinationWritesUsage COMMAND RouteDestinationWrites)
    set_tests_properties(RouteDestinationWritesUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: RouteDestinationWrites ")
endif()

add_executable(RouteReadVariants RouteReadVariants.cpp)
target_link_libraries(RouteReadVariants PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME RouteReadVariantsUsage COMMAND RouteReadVariants)
    set_tests_properties(RouteReadVariantsUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: RouteReadVariants ")
endif()

add_executable(RouteCustomData RouteCustomData.cpp)
target_link_libraries(RouteCustomData PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME RouteCustomDataUsage COMMAND RouteCustomData)
    set_tests_properties(RouteCustomDataUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: RouteCustomData ")
endif()

add_executable(RouteDestinationQueries RouteDestinationQueries.cpp)
target_link_libraries(RouteDestinationQueries PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME RouteDestinationQueriesUsage COMMAND RouteDestinationQueries)
    set_tests_properties(RouteDestinationQueriesUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: RouteDestinationQueries ")
endif()

add_executable(RouteBreaks RouteBreaks.cpp)
target_link_libraries(RouteBreaks PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME RouteBreaksUsage COMMAND RouteBreaks)
    set_tests_properties(RouteBreaksUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: RouteBreaks ")
endif()

ADD_EXECUTABLE(RouteStatus RouteStatus.cpp)
TARGET_LINK_LIBRARIES(RouteStatus route4me)

add_executable(RouteStatusV5 RouteStatusV5.cpp)
target_link_libraries(RouteStatusV5 PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME RouteStatusV5Usage COMMAND RouteStatusV5)
    set_tests_properties(RouteStatusV5Usage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: RouteStatusV5 ")
endif()

add_executable(RouteStopStatus RouteStopStatus.cpp)
target_link_libraries(RouteStopStatus PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME RouteStopStatusUsage COMMAND RouteStopStatus)
    set_tests_properties(RouteStopStatusUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: RouteStopStatus")
endif()

ADD_EXECUTABLE(DeleteRoute DeleteRoute.cpp)
TARGET_LINK_LIBRARIES(DeleteRoute route4me)

ADD_EXECUTABLE(SetGPSPosition SetGPSPosition.cpp)
TARGET_LINK_LIBRARIES(SetGPSPosition route4me)

ADD_EXECUTABLE(TrackDeviceLastLocationHistory TrackDeviceLastLocationHistory.cpp)
TARGET_LINK_LIBRARIES(TrackDeviceLastLocationHistory route4me)

ADD_EXECUTABLE(SingleDriverRoundTrip SingleDriverRoundTrip.cpp)
TARGET_LINK_LIBRARIES(SingleDriverRoundTrip route4me)

ADD_EXECUTABLE(SingleDriverRoute10Stops SingleDriverRoute10Stops.cpp)
TARGET_LINK_LIBRARIES(SingleDriverRoute10Stops route4me)

ADD_EXECUTABLE(MultipleDepotMultipleDriver MultipleDepotMultipleDriver.cpp)
TARGET_LINK_LIBRARIES(MultipleDepotMultipleDriver route4me)

ADD_EXECUTABLE(MultipleDepotMultipleDriverTimeWindows MultipleDepotMultipleDriverTimeWindows.cpp)
TARGET_LINK_LIBRARIES(MultipleDepotMultipleDriverTimeWindows route4me)

ADD_EXECUTABLE(ReOptimization ReOptimization.cpp)
TARGET_LINK_LIBRARIES(ReOptimization route4me)

ADD_EXECUTABLE(GetOptimization GetOptimization.cpp)
TARGET_LINK_LIBRARIES(GetOptimization route4me)

add_executable(OptimizationOperations OptimizationOperations.cpp)
target_link_libraries(OptimizationOperations PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME OptimizationOperationsUsage COMMAND OptimizationOperations)
    set_tests_properties(OptimizationOperationsUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: OptimizationOperations")
endif()

ADD_EXECUTABLE(GetOptimizations GetOptimizations.cpp)
TARGET_LINK_LIBRARIES(GetOptimizations route4me)

ADD_EXECUTABLE(RemoveOptimization RemoveOptimization.cpp)
TARGET_LINK_LIBRARIES(RemoveOptimization route4me)

ADD_EXECUTABLE(OptimizeAndReoptimize OptimizeAndReoptimize.cpp)
TARGET_LINK_LIBRARIES(OptimizeAndReoptimize route4me)

ADD_EXECUTABLE(Login Login.cpp)
TARGET_LINK_LIBRARIES(Login route4me)
if(BUILD_TESTING)
    add_test(NAME LoginUsage COMMAND Login)
    set_tests_properties(LoginUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: Login authenticate")
endif()

add_executable(OALoginRegistration OALoginRegistration.cpp)
target_link_libraries(OALoginRegistration PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME OALoginRegistrationUsage COMMAND OALoginRegistration)
    set_tests_properties(OALoginRegistrationUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: OALoginRegistration ")
endif()

ADD_EXECUTABLE(Register Register.cpp)
TARGET_LINK_LIBRARIES(Register route4me)

ADD_EXECUTABLE(EditMember EditMember.cpp)
TARGET_LINK_LIBRARIES(EditMember route4me)

ADD_EXECUTABLE(DeleteMember DeleteMember.cpp)
TARGET_LINK_LIBRARIES(DeleteMember route4me)

ADD_EXECUTABLE(ActivitiesByType ActivitiesByType.cpp)
TARGET_LINK_LIBRARIES(ActivitiesByType route4me)

ADD_EXECUTABLE(AssetTracking AssetTracking.cpp)
TARGET_LINK_LIBRARIES(AssetTracking route4me)

ADD_EXECUTABLE(GetLocationHistory GetLocationHistory.cpp)
TARGET_LINK_LIBRARIES(GetLocationHistory route4me)

ADD_EXECUTABLE(GPSTracking GPSTracking.cpp)
TARGET_LINK_LIBRARIES(GPSTracking route4me)
if(BUILD_TESTING)
    add_test(NAME GPSTrackingUsage COMMAND GPSTracking)
    set_tests_properties(GPSTrackingUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: GPSTracking")
endif()

add_executable(DeviceGPSHistory DeviceGPSHistory.cpp)
target_link_libraries(DeviceGPSHistory PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME DeviceGPSHistoryUsage COMMAND DeviceGPSHistory)
    set_tests_properties(DeviceGPSHistoryUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: DeviceGPSHistory")
endif()

ADD_EXECUTABLE(AddAddressToOptimization AddAddressToOptimization.cpp)
TARGET_LINK_LIBRARIES(AddAddressToOptimization route4me)

ADD_EXECUTABLE(RemoveOptimizationDestination RemoveOptimizationDestination.cpp)
TARGET_LINK_LIBRARIES(RemoveOptimizationDestination route4me)
if(BUILD_TESTING)
    add_test(NAME RemoveOptimizationDestinationUsage COMMAND RemoveOptimizationDestination)
    set_tests_properties(RemoveOptimizationDestinationUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: RemoveOptimizationDestination")
endif()

ADD_EXECUTABLE(MergeRoutes MergeRoutes.cpp)
TARGET_LINK_LIBRARIES(MergeRoutes route4me)

ADD_EXECUTABLE(ShareRoutes ShareRoutes.cpp)
TARGET_LINK_LIBRARIES(ShareRoutes route4me)

ADD_EXECUTABLE(BatchGeocoding BatchGeocoding.cpp)
TARGET_LINK_LIBRARIES(BatchGeocoding route4me)

add_executable(SingleAddressGeocoding SingleAddressGeocoding.cpp)
target_link_libraries(SingleAddressGeocoding PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME SingleAddressGeocodingUsage COMMAND SingleAddressGeocoding)
    set_tests_properties(SingleAddressGeocodingUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: SingleAddressGeocoding ")
endif()

ADD_EXECUTABLE(ReverseGeocoding ReverseGeocoding.cpp)
TARGET_LINK_LIBRARIES(ReverseGeocoding route4me)
if(BUILD_TESTING)
    add_test(NAME ReverseGeocodingUsage COMMAND ReverseGeocoding)
    set_tests_properties(ReverseGeocodingUsage PROPERTIES PASS_REGULAR_EXPRESSION "ReverseGeocoding LATITUDE,LONGITUDE")
endif()

ADD_EXECUTABLE(GetSingleStreet GetSingleStreet.cpp)
TARGET_LINK_LIBRARIES(GetSingleStreet route4me)

ADD_EXECUTABLE(GetAllStreets GetAllStreets.cpp)
TARGET_LINK_LIBRARIES(GetAllStreets route4me)

ADD_EXECUTABLE(GetStreetsLimited GetStreetsLimited.cpp)
TARGET_LINK_LIBRARIES(GetStreetsLimited route4me)

ADD_EXECUTABLE(GetStreetsZipHouse GetStreetsZipHouse.cpp)
TARGET_LINK_LIBRARIES(GetStreetsZipHouse route4me)

ADD_EXECUTABLE(PurchaseLicense PurchaseLicense.cpp)
TARGET_LINK_LIBRARIES(PurchaseLicense route4me)

add_executable(SubmitUserLicensePurchase SubmitUserLicensePurchase.cpp)
target_link_libraries(SubmitUserLicensePurchase PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME SubmitUserLicensePurchaseUsage COMMAND SubmitUserLicensePurchase)
    set_tests_properties(SubmitUserLicensePurchaseUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: SubmitUserLicensePurchase")
endif()

add_executable(OAStatistics OAStatistics.cpp)
target_link_libraries(OAStatistics PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME OAStatisticsUsage COMMAND OAStatistics)
    set_tests_properties(OAStatisticsUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: OAStatistics")
endif()

add_executable(OAApiKeys OAApiKeys.cpp)
target_link_libraries(OAApiKeys PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME OAApiKeysUsage COMMAND OAApiKeys)
    set_tests_properties(OAApiKeysUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: OAApiKeys")
endif()

add_executable(OAReportSettings OAReportSettings.cpp)
target_link_libraries(OAReportSettings PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME OAReportSettingsUsage COMMAND OAReportSettings)
    set_tests_properties(OAReportSettingsUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: OAReportSettings")
endif()

add_executable(OAParticipantVendor OAParticipantVendor.cpp)
target_link_libraries(OAParticipantVendor PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME OAParticipantVendorUsage COMMAND OAParticipantVendor)
    set_tests_properties(OAParticipantVendorUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: OAParticipantVendor ")
endif()

add_executable(OAStopDetection OAStopDetection.cpp)
target_link_libraries(OAStopDetection PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME OAStopDetectionUsage COMMAND OAStopDetection)
    set_tests_properties(OAStopDetectionUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: OAStopDetection")
endif()

add_executable(OASystemAlgos OASystemAlgos.cpp)
target_link_libraries(OASystemAlgos PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME OASystemAlgosUsage COMMAND OASystemAlgos)
    set_tests_properties(OASystemAlgosUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: OASystemAlgos")
endif()

add_executable(OAAnalysisReads OAAnalysisReads.cpp)
target_link_libraries(OAAnalysisReads PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME OAAnalysisReadsUsage COMMAND OAAnalysisReads)
    set_tests_properties(OAAnalysisReadsUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: OAAnalysisReads")
endif()

add_executable(OAAnalysisDownloads OAAnalysisDownloads.cpp)
target_link_libraries(OAAnalysisDownloads PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME OAAnalysisDownloadsUsage COMMAND OAAnalysisDownloads)
    set_tests_properties(OAAnalysisDownloadsUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: OAAnalysisDownloads")
endif()

add_executable(OARouteData OARouteData.cpp)
target_link_libraries(OARouteData PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME OARouteDataUsage COMMAND OARouteData)
    set_tests_properties(OARouteDataUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: OARouteData ")
endif()

add_executable(OAMemberDevices OAMemberDevices.cpp)
target_link_libraries(OAMemberDevices PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME OAMemberDevicesUsage COMMAND OAMemberDevices)
    set_tests_properties(OAMemberDevicesUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: OAMemberDevices ")
endif()

add_executable(OADepots OADepots.cpp)
target_link_libraries(OADepots PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME OADepotsUsage COMMAND OADepots)
    set_tests_properties(OADepotsUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: OADepots")
endif()

add_executable(DepotTerritory DepotTerritory.cpp)
target_link_libraries(DepotTerritory PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME DepotTerritoryUsage COMMAND DepotTerritory)
    set_tests_properties(DepotTerritoryUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: DepotTerritory ")
endif()

add_executable(OADetectedRoutes OADetectedRoutes.cpp)
target_link_libraries(OADetectedRoutes PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME OADetectedRoutesUsage COMMAND OADetectedRoutes)
    set_tests_properties(OADetectedRoutesUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: OADetectedRoutes")
endif()

add_executable(OAAccountDraw OAAccountDraw.cpp)
target_link_libraries(OAAccountDraw PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME OAAccountDrawUsage COMMAND OAAccountDraw)
    set_tests_properties(OAAccountDrawUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: OAAccountDraw ")
endif()

ADD_EXECUTABLE(VerifyDeviceLicense VerifyDeviceLicense.cpp)
TARGET_LINK_LIBRARIES(VerifyDeviceLicense route4me)
if(BUILD_TESTING)
    add_test(NAME VerifyDeviceLicenseUsage COMMAND VerifyDeviceLicense)
    set_tests_properties(VerifyDeviceLicenseUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: VerifyDeviceLicense DEVICE_ID DEVICE_TYPE")
endif()

ADD_EXECUTABLE(GetSubUsers GetSubUsers.cpp)
TARGET_LINK_LIBRARIES(GetSubUsers route4me)

add_executable(V4MemberWrite V4MemberWrite.cpp)
target_link_libraries(V4MemberWrite PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME V4MemberWriteUsage COMMAND V4MemberWrite)
    set_tests_properties(V4MemberWriteUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: V4MemberWrite")
endif()

add_executable(DepotService DepotService.cpp)
target_link_libraries(DepotService PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME DepotServiceUsage COMMAND DepotService)
    set_tests_properties(DepotServiceUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: DepotService")
endif()

ADD_EXECUTABLE(ValidateSession ValidateSession.cpp)
TARGET_LINK_LIBRARIES(ValidateSession route4me)

ADD_EXECUTABLE(AddConfig AddConfig.cpp)
TARGET_LINK_LIBRARIES(AddConfig route4me)

ADD_EXECUTABLE(GetConfig GetConfig.cpp)
TARGET_LINK_LIBRARIES(GetConfig route4me)

ADD_EXECUTABLE(GetVehicles GetVehicles.cpp)
TARGET_LINK_LIBRARIES(GetVehicles route4me)

add_executable(VehicleTracking VehicleTracking.cpp)
target_link_libraries(VehicleTracking PRIVATE route4me)
if (BUILD_TESTING)
    add_test(NAME VehicleTrackingUsage COMMAND VehicleTracking)
    set_tests_properties(VehicleTrackingUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: VehicleTracking ")
endif()

add_executable(VehicleAssignment VehicleAssignment.cpp)
target_link_libraries(VehicleAssignment PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME VehicleAssignmentUsage COMMAND VehicleAssignment)
    set_tests_properties(VehicleAssignmentUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: VehicleAssignment ")
endif()

add_executable(VehiclesV5 VehiclesV5.cpp)
target_link_libraries(VehiclesV5 PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME VehiclesV5Usage COMMAND VehiclesV5)
    set_tests_properties(VehiclesV5Usage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: VehiclesV5 ")
endif()

add_executable(VehicleLifecycle VehicleLifecycle.cpp)
target_link_libraries(VehicleLifecycle PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME VehicleLifecycleUsage COMMAND VehicleLifecycle)
    set_tests_properties(VehicleLifecycleUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: VehicleLifecycle ")
endif()

ADD_EXECUTABLE(Vendors Vendors.cpp)
TARGET_LINK_LIBRARIES(Vendors route4me)

ADD_EXECUTABLE(VehicleProfiles VehicleProfiles.cpp)
TARGET_LINK_LIBRARIES(VehicleProfiles route4me)

add_executable(Registration Registration.cpp)
target_link_libraries(Registration PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME RegistrationUsage COMMAND Registration)
    set_tests_properties(RegistrationUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: Registration ")
endif()

add_executable(BulkTeamUsers BulkTeamUsers.cpp)
target_link_libraries(BulkTeamUsers PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME BulkTeamUsersUsage COMMAND BulkTeamUsers)
    set_tests_properties(BulkTeamUsersUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: BulkTeamUsers ")
endif()

add_executable(TeamUsers TeamUsers.cpp)
target_link_libraries(TeamUsers PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME TeamUsersUsage COMMAND TeamUsers)
    set_tests_properties(TeamUsersUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: TeamUsers ")
endif()

add_executable(OAUserDeactivation OAUserDeactivation.cpp)
target_link_libraries(OAUserDeactivation PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME OAUserDeactivationUsage COMMAND OAUserDeactivation)
    set_tests_properties(OAUserDeactivationUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: OAUserDeactivation ")
endif()

add_executable(CustomNoteTypes CustomNoteTypes.cpp)
target_link_libraries(CustomNoteTypes PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME CustomNoteTypesUsage COMMAND CustomNoteTypes)
    set_tests_properties(CustomNoteTypesUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: CustomNoteTypes")
endif()

add_executable(NotesV5 NotesV5.cpp)
target_link_libraries(NotesV5 PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME NotesV5Usage COMMAND NotesV5)
    set_tests_properties(NotesV5Usage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: NotesV5 ")
endif()

add_executable(DriverSkills DriverSkills.cpp)
target_link_libraries(DriverSkills PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME DriverSkillsUsage COMMAND DriverSkills)
    set_tests_properties(DriverSkillsUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: DriverSkills ")
endif()

add_executable(VehicleCapacityProfiles VehicleCapacityProfiles.cpp)
target_link_libraries(VehicleCapacityProfiles PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME VehicleCapacityProfilesUsage COMMAND VehicleCapacityProfiles)
    set_tests_properties(VehicleCapacityProfilesUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: VehicleCapacityProfiles ")
endif()

ADD_EXECUTABLE(Telematics Telematics.cpp)
TARGET_LINK_LIBRARIES(Telematics route4me)
if(BUILD_TESTING)
    add_test(NAME TelematicsUsage COMMAND Telematics)
    set_tests_properties(TelematicsUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: Telematics")
endif()

add_executable(OrdersV5 OrdersV5.cpp)
target_link_libraries(OrdersV5 PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME OrdersV5Usage COMMAND OrdersV5)
    set_tests_properties(OrdersV5Usage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: OrdersV5 ")
endif()

add_executable(BatchOrders BatchOrders.cpp)
target_link_libraries(BatchOrders PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME BatchOrdersUsage COMMAND BatchOrders)
    set_tests_properties(BatchOrdersUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: BatchOrders ")
endif()

add_executable(OrderFiltering OrderFiltering.cpp)
target_link_libraries(OrderFiltering PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME OrderFilteringUsage COMMAND OrderFiltering)
    set_tests_properties(OrderFilteringUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: OrderFiltering ")
endif()

ADD_EXECUTABLE(PreviewFile PreviewFile.cpp)
TARGET_LINK_LIBRARIES(PreviewFile route4me)

ADD_EXECUTABLE(UploadFile UploadFile.cpp)
TARGET_LINK_LIBRARIES(UploadFile route4me)
if(BUILD_TESTING)
    add_test(NAME UploadTeamFileUsage COMMAND UploadFile)
    set_tests_properties(UploadTeamFileUsage PROPERTIES PASS_REGULAR_EXPRESSION "UploadFile team FILE")
endif()

add_executable(SaveGeocodedAddresses SaveGeocodedAddresses.cpp)
target_link_libraries(SaveGeocodedAddresses PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME SaveGeocodedAddressesUsage COMMAND SaveGeocodedAddresses)
    set_tests_properties(SaveGeocodedAddressesUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: SaveGeocodedAddresses save ")
endif()

add_executable(OAUserDirectories OAUserDirectories.cpp)
target_link_libraries(OAUserDirectories PRIVATE route4me)
if(BUILD_TESTING)
    add_test(NAME OAUserDirectoriesUsage COMMAND OAUserDirectories)
    set_tests_properties(OAUserDirectoriesUsage PROPERTIES PASS_REGULAR_EXPRESSION "Usage: OAUserDirectories ")
endif()
