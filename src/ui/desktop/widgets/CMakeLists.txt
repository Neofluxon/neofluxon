set(WIDGETS_HEADERS
    NfStyledWidget.h
    NfFlowLayout.h
    NfFlowContainer.h
    NfClickableFrame.h
    NfChoiceGroup.h
    NfArchiveProjectDialog.h
    NfUserTaskDelegate.h
    NfUserTasksWidget.h
    NfUserTasksView.h
    NfScrollStack.h
    NfActionCardButton.h
    NfCollapsibleSection.h
    NfThumbnailDelegate.h
    NfThumbnailsView.h
    NfCentralWidget.h
    NfPanel.h
    NfLeftPanel.h
    NfRightPanel.h
    NfMainMenu.h
    NfPathTreeView.h
    NfLibraryListHeader.h
    NfLibraryListView.h
    NfRepresentationListView.h
    NfLibraryTreeView.h
    NfLibraryBrowser.h
    NfSettingsDialog.h
    metadata/NfKeywordHierarchyEditor.h
    metadata/NfKeywordPicker.h
    metadata/NfKeywordChipsWidget.h
    NfBrowserView.h
    NfFolderView.h
    NfLibraryView.h
    NfNewLibraryDialog.h
    NfPhotoPreviewView.h
    NfTopBar.h
    NfProjectToolBar.h
    NfBrowserTopBar.h
    NfBrowserSortBar.h
    NfBrowserFilterBar.h
    NfBrowserViewModeBar.h
    NfSearchBar.h
    NfSearchCriteriaWidget.h
    # NfBreadcrumbView.h
    metadata/NfImageMetadataPanel.h
    metadata/NfMetadataItemDelegate.h
    metadata/NfMetadataSectionWidget.h
    metadata/NfMetadataKeywordSectionWidget.h
    NfPlacesListView.h
    NfStorageListView.h
    NfSourceBrowser.h
    NfSeparator.h
    NfNewProjectDialog.h
    NfProjectsListView.h
    NfProjectsView.h
    NfProjectCardDelegate.h
    NfProjectView.h
    NfImportToCurrentProjectDialog.h
    NfImportToLibraryDialog.h
    NfImportToNewProjectDialog.h
    NfImportDialogWidgets.h
    NfRemoveProjectDialog.h
)

set(WIDGETS_UTILS
    ../utils/NfDesktopFileManagerUtils.cpp
    ../utils/NfDesktopFileManagerUtils.h
)

set(WIDGETS_SOURCES
    NfStyledWidget.cpp
    NfFlowLayout.cpp
    NfFlowContainer.cpp
    NfClickableFrame.cpp
    NfChoiceGroup.cpp
    NfArchiveProjectDialog.cpp
    NfUserTaskDelegate.cpp
    NfUserTasksWidget.cpp
    NfUserTasksView.cpp
    NfActionCardButton.cpp
    NfScrollStack.cpp
    NfCollapsibleSection.cpp
    NfThumbnailDelegate.cpp
    NfThumbnailsView.cpp
    NfCentralWidget.cpp
    NfPanel.cpp
    NfLeftPanel.cpp
    NfRightPanel.cpp
    NfMainMenu.cpp
    NfPathTreeView.cpp
    NfLibraryListHeader.cpp
    NfLibraryListView.cpp
    NfRepresentationListView.cpp
    NfLibraryTreeView.cpp
    NfLibraryBrowser.cpp
    NfSettingsDialog.cpp
    metadata/NfKeywordHierarchyEditor.cpp
    metadata/NfKeywordPicker.cpp
    metadata/NfKeywordChipsWidget.cpp
    NfBrowserView.cpp
    NfFolderView.cpp
    NfLibraryView.cpp
    NfNewLibraryDialog.cpp
    NfPhotoPreviewView.cpp
    NfTopBar.cpp
    NfProjectToolBar.cpp
    NfBrowserTopBar.cpp
    NfBrowserSortBar.cpp
    NfBrowserFilterBar.cpp
    NfBrowserViewModeBar.cpp
    NfSearchBar.cpp
    NfSearchCriteriaWidget.cpp
 #   NfBreadcrumbView.cpp
    metadata/NfImageMetadataPanel.cpp
    metadata/NfMetadataItemDelegate.cpp
    metadata/NfMetadataSectionWidget.cpp
    metadata/NfMetadataKeywordSectionWidget.cpp
    NfPlacesListView.cpp
    NfStorageListView.cpp
    NfSourceBrowser.cpp
    NfSeparator.cpp
    NfNewProjectDialog.cpp
    NfProjectsListView.cpp
    NfProjectsView.cpp
    NfProjectCardDelegate.cpp
    NfProjectView.cpp
    NfImportToCurrentProjectDialog.cpp
    NfImportToLibraryDialog.cpp
    NfImportToNewProjectDialog.cpp
    NfImportDialogWidgets.cpp
    NfRemoveProjectDialog.cpp
)

add_library(NfDesktopWidgets STATIC
    ${WIDGETS_SOURCES}
    ${WIDGETS_HEADERS}
    ${WIDGETS_UTILS}
)

add_library(${PROJECT_NAME}::DesktopWidgets ALIAS NfDesktopWidgets)

target_include_directories(NfDesktopWidgets PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/metadata
    ${CMAKE_CURRENT_SOURCE_DIR}/../utils
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

# Dependencies
target_link_libraries(NfDesktopWidgets PUBLIC
        Qt6::Widgets
        ${PROJECT_NAME}::CommonUiLibrary
        ${PROJECT_NAME}::DesktopModels
)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_link_libraries(NfDesktopWidgets PUBLIC Qt6::DBus)
endif()
