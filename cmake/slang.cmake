#[[
    Slang
        * Upstream: https://github.com/shader-slang/slang
        * License: Apache 2.0
]]

##########################################################
#                      INSTALLATION                      #
##########################################################

function (setup_slang TARGET)

    message(CHECK_START "Check for Slang compiler")

    find_package(slang CONFIG QUIET)

    if (slang_FOUND)

        message(CHECK_PASS "done")

    else()

        message(CHECK_FAIL "failed")

        set(SLANG_RELEASE_TAG "2025.23.2")
        set(SLANG_RELEASE_URL "https://github.com/shader-slang/slang/releases/download/v${SLANG_RELEASE_TAG}")

        # Fetch binaries depending on the operating system

        if (WIN32 AND CMAKE_SIZEOF_VOID_P EQUAL 8)
            set(SLANG_BINARIES "slang-${SLANG_RELEASE_TAG}-windows-x86_64.tar.gz")
        elseif (UNIX AND CMAKE_SIZEOF_VOID_P EQUAL 8)
            set(SLANG_BINARIES "slang-${SLANG_RELEASE_TAG}-linux-x86_64.tar.gz")
        else()
            message(
                FATAL_ERROR
                "No prebuilt Slang binaries configured for platform ${CMAKE_SYSTEM_NAME} / ${CMAKE_SYSTEM_PROCESSOR}"
            )
        endif()

        # Set up download/install paths

        set(SLANG_BINARIES_URL "${SLANG_RELEASE_URL}/${SLANG_BINARIES}")
        set(SLANG_INSTALL_DIR "${CMAKE_BINARY_DIR}/external/slang")

        # If compiler binary doesn't exist yet

        if (NOT EXISTS "${SLANG_INSTALL_DIR}/bin/slangc" AND NOT EXISTS "${SLANG_INSTALL_DIR}/bin/slangc.exe")

            # Download the binaries
            message(STATUS "Downloading Slang binaries from ${SLANG_BINARIES_URL}")

            set(SLANG_BINARIES_ARCHIVE "${CMAKE_BINARY_DIR}/${SLANG_BINARIES}")

            file(DOWNLOAD
                "${SLANG_BINARIES_URL}"
                "${SLANG_BINARIES_ARCHIVE}"
                SHOW_PROGRESS
                STATUS DOWNLOAD_STATUS
                LOG DOWNLOAD_LOG
            )

            # Check if the download succeeded
            list(GET DOWNLOAD_STATUS 0 DOWNLOAD_STATUS_CODE)

            if (NOT DOWNLOAD_STATUS_CODE EQUAL 0)
                message(FATAL_ERROR "Failed downloading Slang binaries:\n${DOWNLOAD_LOG}")
            else()
                message(STATUS "Finished downloading Slang binaries")
            endif()

            # Extract the downloaded binaries archive into the installation directory
            file(MAKE_DIRECTORY "${SLANG_INSTALL_DIR}")

            file(ARCHIVE_EXTRACT INPUT "${SLANG_BINARIES_ARCHIVE}" DESTINATION "${SLANG_INSTALL_DIR}")

            # Remove the binaries archive
            file(REMOVE_RECURSE "${SLANG_BINARIES_ARCHIVE}")

        endif()

        list(APPEND CMAKE_PREFIX_PATH "${SLANG_INSTALL_DIR}")

        find_package(slang CONFIG REQUIRED)

    endif()

    target_link_libraries(${TARGET} PRIVATE slang::slang)

    message(STATUS "Linked Slang library")

endfunction()
