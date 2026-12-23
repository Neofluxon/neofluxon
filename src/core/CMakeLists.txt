#find_package(OpenMP REQUIRED)
find_package(PkgConfig REQUIRED)
find_package(ZLIB REQUIRED)
find_package(PNG REQUIRED)
find_package(SQLite3 REQUIRED)

pkg_check_modules(JPEG_TURBO REQUIRED libturbojpeg)
pkg_check_modules(EXIV2 REQUIRED exiv2)
pkg_check_modules(INIREADER REQUIRED IMPORTED_TARGET INIReader)
find_path(STB_INCLUDE_DIR stb_image_resize2.h PATH_SUFFIXES stb)

if(STB_INCLUDE_DIR)
    message(STATUS "Found stb_image_resize2.h at: ${STB_INCLUDE_DIR}")
else()
    message(FATAL_ERROR "stb_image_resize2.h not found! Install libstb-dev.")
endif()

set(CORE_HEADERS
        NfLimits.h
        NfErrorCode.h
        utils/NfFileUtils.h
        utils/NfStringUtils.h
        utils/NfTimeUtils.h
        utils/NfScopedTimer.h
        NfFolderFiles.h
        NfApplicationPaths.h
        NfDiskCache.h
        NfSettings.h
        NfThreadAllocationManager.h
        NeofluxonCore.h
        Neofluxon.h
        NfRequest.h
        NfCache.h
        NfThreadPool.h
        NfImageData.h
        NfImageDecoderFactory.h
        NfImageDecoder.h
        NfImage.h
        NfImageTask.h
        metadata/NfExifMetadataExtractor.h
        metadata/NfXmpReader.h
        metadata/NfXmpWriter.h
        metadata/NfXmpNamespace.h
        metadata/NfSidecar.h
        metadata/NfKeywordCodec.h
        metadata/NfTabIndentedKeywordCodec.h
        metadata/NfKeywordCodecFactory.h
        metadata/NfKeywordHierarchyManager.h
        NfJpegImageDecoder.h
        NfLogger.h
        NfPhotoSource.h
        NfImportOptions.h
        NfImportMetadataUtils.h
        NfFilesystemPhotoSource.h
        NfFilesystemPhotoScanTask.h
        NfPhotoScanner.h
        NfPhotoId.h
        NfPhoto.h
        NfSupportedFormats.h
        NfPhotoSummary.h
        metadata/NfPhotoMetadata.h
        metadata/NfPhotoMetadataExtractor.h
        NfDirectoryIterator.h
        NfPhotoDirectoryIterator.h
        NfPhotoLoader.h
        metadata/NfPhotoMetadataManager.h
        metadata/NfPhotoMetadataTask.h
        metadata/NfPhotoMetadataUpdateTask.h
        NfPngImageDecoder.h
        NfPreview.h
        NfPreviewTask.h
        NfRawImageDecoder.h
        NfScheduler.h
        NfTask.h
        NfTimer.h
        NfUserTask.h
        NfUserTaskData.h
        NfImportFolderTaskData.h
        NfImportFolderTask.h
        NfFolderFiles.h
        NfPathScanner.h
        NfUserTaskManager.h
        NfThumbnail.h
        NfThumbnailTask.h
        NfDatabase.h
        library/NfLibrary.h
        library/NfSourceRecords.h
        library/NfLibraryPhotoSource.h
        library/NfLibraryPhotoScanTask.h
        library/NfLibraryManager.h
        library/NfLibraryRepresentation.h
        library/NfLibraryTreeNode.h
        library/NfLibraryTreeSnapshot.h
        library/NfLibraryTreeTask.h
        projects/NfProjectInfo.h
        projects/NfProjectData.h
        projects/NfProjectsManager.h
        projects/NfProjectQuery.h
        projects/NfProjectPhotoSource.h
        projects/NfProjectPhotoScanTask.h
        projects/NfImportToProjectTaskData.h
        projects/NfImportToProjectTask.h
        projects/NfArchiveProjectTaskData.h
        projects/NfArchiveProjectTask.h
        projects/NfRemoveProjectTaskData.h
        projects/NfRemoveProjectTask.h
 )

set(CORE_SOURCES
        utils/NfTimeUtils.cpp
        utils/NfFileUtils.cpp
        utils/NfStringUtils.cpp
        NfApplicationPaths.cpp
        NfDiskCache.cpp
        NfSettings.cpp
        NfThreadAllocationManager.cpp
        NeofluxonCore.cpp
        NfCache.cpp
        NfThreadPool.cpp
        NfImage.cpp
        NfImageData.cpp
        NfImageDecoder.cpp
        NfImageDecoderFactory.cpp
        NfImageTask.cpp
        metadata/NfExifMetadataExtractor.cpp
        metadata/NfXmpReader.cpp
        metadata/NfXmpWriter.cpp
        metadata/NfSidecar.cpp
        metadata/NfTabIndentedKeywordCodec.cpp
        metadata/NfKeywordCodecFactory.cpp
        metadata/NfKeywordHierarchyManager.cpp
        NfJpegImageDecoder.cpp
        NfLogger.cpp
        NfFilesystemPhotoSource.cpp
        NfFilesystemPhotoScanTask.cpp
        NfPhotoScanner.cpp
        NfPhotoId.cpp
        NfPhoto.cpp
        metadata/NfPhotoMetadataExtractor.cpp
        NfDirectoryIterator.cpp
        NfPhotoDirectoryIterator.cpp
        NfPhotoLoader.cpp
        metadata/NfPhotoMetadataManager.cpp
        metadata/NfPhotoMetadataTask.cpp
        metadata/NfPhotoMetadataUpdateTask.cpp
        NfPngImageDecoder.cpp
        NfPreview.cpp
        NfPreviewTask.cpp
        NfRawImageDecoder.cpp
        NfScheduler.cpp
        NfTask.cpp
        NfTimer.cpp
        NfUserTask.cpp
        NfImportFolderTask.cpp
        NfPathScanner.cpp
        NfUserTaskManager.cpp
        NfThumbnail.cpp
        NfThumbnailTask.cpp
        NfDatabase.cpp
        NfImportMetadataUtils.cpp
        library/NfLibrary.cpp
        library/NfLibraryPhotoSource.cpp
        library/NfLibraryPhotoScanTask.cpp
        library/NfLibraryManager.cpp
        library/NfLibraryRepresentation.cpp
        library/NfLibraryTreeNode.cpp
        library/NfLibraryTreeTask.cpp
        projects/NfProjectsManager.cpp
        projects/NfImportToProjectTask.cpp
        projects/NfProjectPhotoSource.cpp
        projects/NfProjectPhotoScanTask.cpp
        projects/NfArchiveProjectTask.cpp
        projects/NfRemoveProjectTask.cpp
)

add_library(NfCore STATIC
    ${CORE_SOURCES}
    ${CORE_HEADERS}
)

add_library(${PROJECT_NAME}::CoreLibrary ALIAS NfCore)

target_include_directories(NfCore PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/utils
    ${CMAKE_CURRENT_SOURCE_DIR}/metadata
    ${CMAKE_CURRENT_SOURCE_DIR}/library
    ${CMAKE_CURRENT_SOURCE_DIR}/projects
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${JPEG_TURBO_INCLUDE_DIRS}
    ${EXIV2_INCLUDE_DIRS}
    ${STB_INCLUDE_DIR}
    ${PNG_INCLUDE_DIRS}
    ${ZLIB_INCLUDE_DIRS}
    ${SQLite3_INCLUDE_DIRS}
)

target_link_libraries(NfCore PRIVATE
        raw
#        OpenMP::OpenMP_CXX
        ${JPEG_TURBO_LIBRARIES}
        ${EXIV2_LIBRARIES}
        PkgConfig::INIREADER
        ${PNG_LIBRARIES}
        ${ZLIB_LIBRARIES}
        SQLite::SQLite3
)
