#ifndef YIPHOP_FOLDERS_H_
#define YIPHOP_FOLDERS_H_

// yiphop: the folders that Projects, Samples, Export and Mod at the card's
// root stand for. They are set in the settings file and
// mounted by the host (HostPlatform); Config > System > Folders shows them.

enum YiphopFolder
{
    kYiphopProjectsFolder,
    kYiphopSamplesFolder,
    kYiphopExportFolder,
    kYiphopModFolder,
    kYiphopFolderCount
};

// The setting for display: "~/Documents/Y/Projects", an absolute path,
// "Data folder", or for Export and Mod "In Projects". The pointer stays
// the same; the text is set when the host starts.
const char** yiphopFolderText(YiphopFolder which);

// The settings file, where the folders are changed, for display
// ("~/.yiphop/.config.set"). Same lifetime as above.
const char** yiphopSettingsFileText();

#endif
