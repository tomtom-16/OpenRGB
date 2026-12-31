/*---------------------------------------------------------*\
| ProfileManager.cpp                                        |
|                                                           |
|   OpenRGB profile manager                                 |
|                                                           |
|   Adam Honse <calcprogrammer1@gmail.com>      09 Nov 2025 |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include <fstream>
#include <memory>
#include <QFile>
#include <iostream>
#include <cstring>
#include "filesystem.h"
#include "JsonUtils.h"
#include "LogManager.h"
#include "NetworkClient.h"
#include "NetworkProtocol.h"
#include "NetworkServer.h"
#include "PluginManagerInterface.h"
#include "ProfileManager.h"
#include "ResourceManager.h"
#include "RGBController_Dummy.h"
#include "SettingsManager.h"
#include "StringUtils.h"

#define OPENRGB_PROFILE_HEADER  "OPENRGB_PROFILE"
#define OPENRGB_PROFILE_VERSION OPENRGB_SDK_PROTOCOL_VERSION

/*---------------------------------------------------------*\
| ProfileManager name for log entries                       |
\*---------------------------------------------------------*/
const char* PROFILEMANAGER = "ProfileManager";

ProfileManager::ProfileManager(const filesystem::path& config_dir)
{
    /*-----------------------------------------------------*\
    | Initialize configuration directory and update profile |
    | list                                                  |
    \*-----------------------------------------------------*/
    SetConfigurationDirectory(config_dir);
    UpdateProfileList();

    /*-----------------------------------------------------*\
    | Initialize active state variables                     |
    \*-----------------------------------------------------*/
    active_profile                          = "";
    active_base_color                       = 0;
    active_base_color_enabled               = false;

    /*-----------------------------------------------------*\
    | Create ProfileManager settings schema                 |
    \*-----------------------------------------------------*/
    SettingsManager*    settings_manager                                        = ResourceManager::get()->GetSettingsManager();
    json                profilemanager_settings_schema;

    profilemanager_settings_schema["exit_profile"]["title"]                     = QT_TRANSLATE_NOOP("Settings", "Load Profile on Exit");
    profilemanager_settings_schema["exit_profile"]["type"]                      = "profile";
    profilemanager_settings_schema["exit_profile"]["description"]               = QT_TRANSLATE_NOOP("Settings", "Profile to load when OpenRGB exits");

    profilemanager_settings_schema["open_profile"]["title"]                     = QT_TRANSLATE_NOOP("Settings", "Load Profile on Open");
    profilemanager_settings_schema["open_profile"]["type"]                      = "profile";
    profilemanager_settings_schema["open_profile"]["description"]               = QT_TRANSLATE_NOOP("Settings", "Profile to load when OpenRGB opens");

    profilemanager_settings_schema["resume_profile"]["title"]                   = QT_TRANSLATE_NOOP("Settings", "Load Profile on Resume");
    profilemanager_settings_schema["resume_profile"]["type"]                    = "profile";
    profilemanager_settings_schema["resume_profile"]["description"]             = QT_TRANSLATE_NOOP("Settings", "Profile to load after system resumes from sleep");

    profilemanager_settings_schema["service_shutdown_profile"]["title"]         = QT_TRANSLATE_NOOP("Settings", "Load Profile on Service Shutdown");
    profilemanager_settings_schema["service_shutdown_profile"]["type"]          = "profile";
    profilemanager_settings_schema["service_shutdown_profile"]["description"]   = QT_TRANSLATE_NOOP("Settings", "Profile to load when the OpenRGB background service shuts down");

    profilemanager_settings_schema["service_startup_profile"]["title"]          = QT_TRANSLATE_NOOP("Settings", "Load Profile on Service Startup");
    profilemanager_settings_schema["service_startup_profile"]["type"]           = "profile";
    profilemanager_settings_schema["service_startup_profile"]["description"]    = QT_TRANSLATE_NOOP("Settings", "Profile to load when the OpenRGB background service starts up");

    profilemanager_settings_schema["suspend_profile"]["title"]                  = QT_TRANSLATE_NOOP("Settings", "Load Profile on Suspend");
    profilemanager_settings_schema["suspend_profile"]["type"]                   = "profile";
    profilemanager_settings_schema["suspend_profile"]["description"]            = QT_TRANSLATE_NOOP("Settings", "Profile to load before system enters sleep mode");

    settings_manager->RegisterSettingsSchemaOrder("ProfileManager", QT_TRANSLATE_NOOP("Settings", "Profile Manager"), profilemanager_settings_schema, 1);

    /*-----------------------------------------------------*\
    | Read in profile manager settings and initialize any   |
    | missing settings to defaults                          |
    \*-----------------------------------------------------*/
    json                profilemanager_settings             = settings_manager->GetSettings("ProfileManager");
    bool                new_settings_keys                   = false;

    if(!profilemanager_settings.contains("open_profile"))
    {
        json profile;;
        profile["enabled"]                                  = false;
        profile["name"]                                     = "";
        profilemanager_settings["open_profile"]             = profile;
        new_settings_keys                                   = true;
    }

    if(!profilemanager_settings.contains("exit_profile"))
    {
        json profile;
        profile["enabled"]                                  = false;
        profile["name"]                                     = "";
        profilemanager_settings["exit_profile"]             = profile;
        new_settings_keys                                   = true;
    }

    if(!profilemanager_settings.contains("resume_profile"))
    {
        json profile;
        profile["enabled"]                                  = false;
        profile["name"]                                     = "";
        profilemanager_settings["resume_profile"]           = profile;
        new_settings_keys                                   = true;
    }

    if(!profilemanager_settings.contains("service_shutdown_profile"))
    {
        json profile;
        profile["enabled"]                                  = false;
        profile["name"]                                     = "";
        profilemanager_settings["service_shutdown_profile"] = profile;
        new_settings_keys                                   = true;
    }

    if(!profilemanager_settings.contains("service_startup_profile"))
    {
        json profile;
        profile["enabled"]                                  = false;
        profile["name"]                                     = "";
        profilemanager_settings["service_startup_profile"]  = profile;
        new_settings_keys                                   = true;
    }

    if(!profilemanager_settings.contains("suspend_profile"))
    {
        json profile;
        profile["enabled"]                                  = false;
        profile["name"]                                     = "";
        profilemanager_settings["suspend_profile"]          = profile;
        new_settings_keys                                   = true;
    }

    /*-----------------------------------------------------*\
    | Save the settings if new default values have been     |
    | inserted                                              |
    \*-----------------------------------------------------*/
    if(new_settings_keys)
    {
        settings_manager->SetSettings("ProfileManager", profilemanager_settings);
        settings_manager->SaveSettings();
    }

    /*-----------------------------------------------------*\
    | Initialize manually configured controllers list       |
    \*-----------------------------------------------------*/
    manually_configured_rgb_controllers = GetControllerListFromSavedConfiguration();
}

ProfileManager::~ProfileManager()
{

}

void ProfileManager::ApplyActiveProfilePluginData()
{
    /*-----------------------------------------------------*\
    | The server only sends profile data to the clients     |
    | connected at the time it loads, and plugins only      |
    | exist in the GUI, so read it back here                |
    \*-----------------------------------------------------*/
    if(!active_profile.empty() && ResourceManager::get()->IsLocalClient() && (ResourceManager::get()->GetLocalClient()->GetSupportsProfileManagerAPI()))
    {
        LOG_DEBUG("[%s] Reading active profile for plugin data: %s", PROFILEMANAGER, active_profile.c_str());

        OnProfileLoaded(ResourceManager::get()->GetLocalClient()->ProfileManager_DownloadProfile(active_profile));
    }
}

void ProfileManager::ClearActiveProfile()
{
    /*-------------------------------------------------*\
    | Clear stored active profile data                  |
    \*-------------------------------------------------*/
    std::vector active_rgb_controllers_copy = active_rgb_controllers;

    active_base_color_enabled               = false;
    active_base_color                       = 0;
    active_rgb_controllers.clear();

    for(unsigned int controller_idx = 0; controller_idx < active_rgb_controllers_copy.size(); controller_idx++)
    {
        delete active_rgb_controllers_copy[controller_idx];
    }

    if(ResourceManager::get()->IsLocalClient() && ResourceManager::get()->GetLocalClient()->GetSupportsProfileManagerAPI())
    {
        ResourceManager::get()->GetLocalClient()->ProfileManager_ClearActiveProfile();
    }

    SetActiveProfile("");
}

void ProfileManager::DeleteProfile(std::string profile_name)
{
    if(ResourceManager::get()->IsLocalClient() && (ResourceManager::get()->GetLocalClient()->GetSupportsProfileManagerAPI()))
    {
        ResourceManager::get()->GetLocalClient()->ProfileManager_DeleteProfile(profile_name);
    }
    else
    {
        filesystem::path filename = profile_directory / StringUtils::make_filename(profile_name);
        filename.concat(".json");

        filesystem::remove(filename);
    }

    UpdateProfileList();
}

std::string ProfileManager::GetActiveProfile()
{
    return(active_profile);
}

std::vector<RGBController*> ProfileManager::GetControllerListFromLegacyProfile(std::string profile_name, bool sizes, bool* complete)
{
    if(complete)
    {
        *complete = false;
    }

    filesystem::path filename = configuration_directory / StringUtils::make_filename(profile_name);
    if(sizes)
    {
        filename.concat(".ors");
    }
    else if(filename.extension() != ".orp")
    {
        filename.concat(".orp");
    }

    std::ifstream profile_file(filename, std::ios::binary | std::ios::ate);
    if(!profile_file)
    {
        return {};
    }

    const std::streamoff file_size = profile_file.tellg();
    char profile_header[sizeof(OPENRGB_PROFILE_HEADER)];
    unsigned int profile_version = 0;
    profile_file.seekg(0);
    if(!profile_file.read(profile_header, sizeof(profile_header))
    || !profile_file.read(reinterpret_cast<char*>(&profile_version), sizeof(profile_version))
    || std::memcmp(profile_header, OPENRGB_PROFILE_HEADER, sizeof(profile_header)) != 0
    || profile_version > OPENRGB_PROFILE_VERSION)
    {
        LOG_WARNING("[%s] Invalid legacy profile header: %s", PROFILEMANAGER, filename.string().c_str());
        return {};
    }

    // Legacy profile version 1 used SDK protocol 0.
    if(profile_version == 1)
    {
        profile_version = 0;
    }

    std::vector<std::unique_ptr<RGBController>> decoded;
    std::streamoff remaining = file_size - sizeof(profile_header) - sizeof(profile_version);
    while(remaining > 0)
    {
        unsigned int record_size = 0;
        if(!profile_file.read(reinterpret_cast<char*>(&record_size), sizeof(record_size))
        || record_size <= sizeof(record_size) || record_size > remaining)
        {
            LOG_WARNING("[%s] Incomplete legacy controller record: %s", PROFILEMANAGER, filename.string().c_str());
            return {};
        }

        std::vector<unsigned char> data(record_size - sizeof(record_size));
        if(!profile_file.read(reinterpret_cast<char*>(data.data()), data.size()))
        {
            LOG_WARNING("[%s] Could not read legacy controller record: %s", PROFILEMANAGER, filename.string().c_str());
            return {};
        }

        auto controller = std::make_unique<RGBController_Dummy>();
        if(RGBController::SetDeviceDescription(data.data(), data.size(), controller.get(), profile_version) != data.data() + data.size())
        {
            LOG_WARNING("[%s] Invalid legacy controller record: %s", PROFILEMANAGER, filename.string().c_str());
            return {};
        }

        decoded.push_back(std::move(controller));
        remaining -= record_size;
    }

    std::vector<RGBController*> controllers;
    controllers.reserve(decoded.size());
    for(auto& controller : decoded)
    {
        controllers.push_back(controller.release());
    }
    if(complete)
    {
        *complete = true;
    }

    return(controllers);
}

std::vector<RGBController*> ProfileManager::GetControllerListFromProfileJson(nlohmann::json profile_json)
{
    std::vector<RGBController*> profile_controllers;

    /*-----------------------------------------------------*\
    | Read list of controllers from profile                 |
    \*-----------------------------------------------------*/
    if(profile_json.contains("controllers"))
    {
        for(std::size_t controller_idx = 0; controller_idx < profile_json["controllers"].size(); controller_idx++)
        {
            RGBController_Dummy * profile_controller = new RGBController_Dummy();

            RGBController::SetDeviceDescriptionJSON(profile_json["controllers"][controller_idx], profile_controller);

            profile_controllers.push_back(profile_controller);
        }
    }

    return(profile_controllers);
}

std::vector<RGBController*> ProfileManager::GetControllerListFromProfileName(std::string profile_name)
{
    return(GetControllerListFromProfileJson(ReadProfileJSON(profile_name)));
}

std::vector<RGBController*> ProfileManager::GetControllerListFromSavedConfiguration()
{
    /*-----------------------------------------------------*\
    | Read the configuration JSON from the file             |
    \*-----------------------------------------------------*/
    filesystem::path    filename    = configuration_directory / "Configuration.json";
    nlohmann::json      config_json = ReadProfileFileJSON(filename);

    return(GetControllerListFromProfileJson(config_json));
}

std::vector<std::string> ProfileManager::GetProfileList()
{
    return(profile_list);
}

unsigned char * ProfileManager::GetProfileListDescription()
{
    unsigned int data_ptr = 0;
    unsigned int data_size = 0;

    /*-----------------------------------------------------*\
    | Calculate data size                                   |
    \*-----------------------------------------------------*/
     unsigned short num_profiles = (unsigned short)profile_list.size();

     data_size += sizeof(data_size);
     data_size += sizeof(num_profiles);

    for(unsigned int i = 0; i < num_profiles; i++)
    {
        data_size += sizeof (unsigned short);
        data_size += (unsigned int)strlen(profile_list[i].c_str()) + 1;
    }

    /*-----------------------------------------------------*\
    | Create data buffer                                    |
    \*-----------------------------------------------------*/
    unsigned char *data_buf = new unsigned char[data_size];

    /*-----------------------------------------------------*\
    | Copy in data size                                     |
    \*-----------------------------------------------------*/
    memcpy(&data_buf[data_ptr], &data_size, sizeof(data_size));
    data_ptr += sizeof(data_size);

    /*-----------------------------------------------------*\
    | Copy in num_profiles                                  |
    \*-----------------------------------------------------*/
    memcpy(&data_buf[data_ptr], &num_profiles, sizeof(num_profiles));
    data_ptr += sizeof(num_profiles);

    /*-----------------------------------------------------*\
    | Copy in profile names (size+data)                     |
    \*-----------------------------------------------------*/
    for(unsigned int i = 0; i < num_profiles; i++)
    {
        unsigned short name_len = (unsigned short)strlen(profile_list[i].c_str()) + 1;

        memcpy(&data_buf[data_ptr], &name_len, sizeof(name_len));
        data_ptr += sizeof(name_len);

        strcpy((char *)&data_buf[data_ptr], profile_list[i].c_str());
        data_ptr += name_len;
    }

    return(data_buf);
}

bool ProfileManager::LoadAutoProfileExit()
{
    return(LoadAutoProfile("exit_profile"));
}

bool ProfileManager::LoadAutoProfileOpen()
{
    return(LoadAutoProfile("open_profile"));
}

bool ProfileManager::LoadAutoProfileResume()
{
    return(LoadAutoProfile("resume_profile"));
}

bool ProfileManager::LoadAutoProfileServiceShutdown()
{
    return(LoadAutoProfile("service_shutdown_profile"));
}

bool ProfileManager::LoadAutoProfileServiceStartup()
{
    return(LoadAutoProfile("service_startup_profile"));
}

bool ProfileManager::LoadAutoProfileSuspend()
{
    return(LoadAutoProfile("suspend_profile"));
}

bool ProfileManager::LoadControllerActiveProfile(RGBController* load_controller)
{
    if(active_profile == "")
    {
        return false;
    }
    else
    {
        return(LoadControllerFromListWithOptions(active_rgb_controllers, load_controller, false, true));
    }
}

bool ProfileManager::LoadControllerConfiguration(RGBController* load_controller)
{
    return(LoadControllerFromListWithOptions(manually_configured_rgb_controllers, load_controller, true, false));
}

bool ProfileManager::LoadProfile(std::string profile_name)
{
    if(ResourceManager::get()->IsLocalClient() && (ResourceManager::get()->GetLocalClient()->GetSupportsProfileManagerAPI()))
    {
        ResourceManager::get()->GetLocalClient()->ProfileManager_LoadProfile(profile_name);

        return(true);
    }
    else
    {
        bool success = false;

        success = LoadProfileWithOptions(profile_name, false, true);

        return(success);
    }
}

void ProfileManager::OnProfileAboutToLoad()
{
    /*-------------------------------------------------*\
    | Signal to plugins that a profile is about to load |
    \*-------------------------------------------------*/
    PluginManagerInterface* plugin_manager = ResourceManager::get()->GetPluginManager();

    if(plugin_manager != NULL)
    {
        plugin_manager->OnProfileAboutToLoad();
    }

    SignalProfileManagerUpdate(PROFILEMANAGER_UPDATE_REASON_PROFILE_ABOUT_TO_LOAD);
}

void ProfileManager::OnProfileLoaded(std::string profile_json_string)
{
    nlohmann::json profile_json;
    JsonUtils::JsonParse(profile_json_string, profile_json);

    /*-------------------------------------------------*\
    | Get plugin profile data                           |
    \*-------------------------------------------------*/
    PluginManagerInterface* plugin_manager = ResourceManager::get()->GetPluginManager();

    if(plugin_manager != NULL && profile_json.contains("plugins"))
    {
        plugin_manager->OnProfileLoad(profile_json["plugins"]);
    }
}

void ProfileManager::RegisterProfileManagerCallback(ProfileManagerCallback new_callback, void * new_callback_arg)
{
    ProfileManagerCallbackMutex.lock();

    for(size_t idx = 0; idx < ProfileManagerCallbacks.size(); idx++)
    {
        if(ProfileManagerCallbacks[idx] == new_callback && ProfileManagerCallbackArgs[idx] == new_callback_arg)
        {
            ProfileManagerCallbackMutex.unlock();

            LOG_TRACE("[%s] Tried to register an already registered ProfileManager callback, skipping.  Total callbacks registered: %d", PROFILEMANAGER, ProfileManagerCallbacks.size());

            return;
        }
    }

    ProfileManagerCallbacks.push_back(new_callback);
    ProfileManagerCallbackArgs.push_back(new_callback_arg);

    ProfileManagerCallbackMutex.unlock();

    LOG_TRACE("[%s] Registered ProfileManager callback.  Total callbacks registered: %d", PROFILEMANAGER, ProfileManagerCallbacks.size());
}

void ProfileManager::UnregisterProfileManagerCallback(ProfileManagerCallback callback, void * callback_arg)
{
    ProfileManagerCallbackMutex.lock();

    for(size_t idx = 0; idx < ProfileManagerCallbacks.size(); idx++)
    {
        if(ProfileManagerCallbacks[idx] == callback && ProfileManagerCallbackArgs[idx] == callback_arg)
        {
            ProfileManagerCallbacks.erase(ProfileManagerCallbacks.begin() + idx);
            ProfileManagerCallbackArgs.erase(ProfileManagerCallbackArgs.begin() + idx);
        }
    }

    ProfileManagerCallbackMutex.unlock();

    LOG_TRACE("[%s] Unregistered ProfileManager callback.  Total callbacks registered: %d", PROFILEMANAGER, ProfileManagerCallbackArgs.size());
}

nlohmann::json ProfileManager::ReadProfileJSON(std::string profile_name)
{
    nlohmann::json profile_json;

    if(ResourceManager::get()->IsLocalClient() && (ResourceManager::get()->GetLocalClient()->GetSupportsProfileManagerAPI()))
    {
        JsonUtils::JsonParse(ResourceManager::get()->GetLocalClient()->ProfileManager_DownloadProfile(profile_name), profile_json);
    }
    else
    {
        /*-------------------------------------------------*\
        | File extension for v6+ profiles is .json          |
        \*-------------------------------------------------*/
        profile_name = StringUtils::make_filename(profile_name) + ".json";

        /*-------------------------------------------------*\
        | Read the profile JSON from the file               |
        \*-------------------------------------------------*/
        filesystem::path profile_path = profile_directory / filesystem::u8path(profile_name);

        profile_json = ReadProfileFileJSON(profile_path);
    }

    return(profile_json);
}

bool ProfileManager::SaveProfile(std::string profile_name)
{
    /*-----------------------------------------------------*\
    | If a name was entered, save the profile file          |
    \*-----------------------------------------------------*/
    if(profile_name != "")
    {
        /*-------------------------------------------------*\
        | Get the existing profile JSON data                |
        \*-------------------------------------------------*/
        nlohmann::json existing_profile_json = ReadProfileJSON(profile_name);

        /*-------------------------------------------------*\
        | Read the existing profile's base color settings   |
        \*-------------------------------------------------*/
        RGBColor    base_color          = 0;
        bool        base_color_enabled  = false;

        if(existing_profile_json.contains("base_color"))
        {
            base_color          = existing_profile_json["base_color"];
            base_color_enabled  = true;
        }

        /*-------------------------------------------------*\
        | Read the existing profile's controller states     |
        \*-------------------------------------------------*/
        std::vector<RGBController*> existing_controllers = GetControllerListFromProfileJson(existing_profile_json);

        /*-------------------------------------------------*\
        | If updating an existing profile, only save        |
        | controller states if the existing profile had one |
        | or more saved controller states already.          |
        | If creating a new profile, always save controller |
        | states.                                           |
        \*-------------------------------------------------*/
        bool save_controllers = (existing_profile_json.empty()) || (!existing_profile_json.empty() && !existing_controllers.empty());

        /*-------------------------------------------------*\
        | Get the list of controllers from the resource     |
        | manager                                           |
        \*-------------------------------------------------*/
        std::vector<RGBController *> controllers = ResourceManager::get()->GetRGBControllers();

        /*-------------------------------------------------*\
        | Start filling in profile json data                |
        \*-------------------------------------------------*/
        nlohmann::json profile_json;

        profile_json["profile_version"] = OPENRGB_PROFILE_VERSION;
        profile_json["profile_name"]    = profile_name;

        /*-------------------------------------------------*\
        | Write base color data if enabled                  |
        \*-------------------------------------------------*/
        if(base_color_enabled)
        {
            profile_json["base_color"] = base_color;
        }

        /*-------------------------------------------------*\
        | Write controller data for each controller if      |
        | enabled                                           |
        \*-------------------------------------------------*/
        if(save_controllers)
        {
            std::size_t new_profile_controller_index = 0;

            for(std::size_t controller_index = 0; controller_index < controllers.size(); controller_index++)
            {
                /*-----------------------------------------*\
                | Read the controller data for this         |
                | controller into the profile json          |
                \*-----------------------------------------*/
                profile_json["controllers"][new_profile_controller_index] = RGBController::GetDeviceDescriptionJSON(controllers[controller_index]);
                new_profile_controller_index++;
            }

            /*---------------------------------------------*\
            | Loop through the previously saved controllers |
            | and add any controllers that were previously  |
            | saved but not in the current controllers list |
            \*---------------------------------------------*/
            for(std::size_t existing_controller_index = 0; existing_controller_index < existing_controllers.size(); existing_controller_index++)
            {
                bool found = false;

                for(std::size_t controller_index = 0; controller_index < controllers.size(); controller_index++)
                {
                    if(RGBController::CompareControllers(existing_controllers[existing_controller_index], controllers[controller_index]))
                    {
                        found = true;
                        break;
                    }
                }

                if(!found)
                {
                /*-----------------------------------------*\
                | Read the controller data for this         |
                | controller into the profile json          |
                \*-----------------------------------------*/
                    profile_json["controllers"][new_profile_controller_index] = RGBController::GetDeviceDescriptionJSON(existing_controllers[existing_controller_index]);
                    new_profile_controller_index++;
                }
            }
        }

        /*-------------------------------------------------*\
        | Preserve plugin data when no plugin manager is    |
        | available to refresh it.                          |
        \*-------------------------------------------------*/
        if(existing_profile_json.contains("plugins"))
        {
            profile_json["plugins"] = existing_profile_json["plugins"];
        }

        /*-------------------------------------------------*\
        | Get plugin profile data if the plugin manager is  |
        | available.  If updating existing profile, only    |
        | update the plugins saved in that profile.         |
        | Otherwise, save all plugins.                      |
        \*-------------------------------------------------*/
        PluginManagerInterface* plugin_manager = ResourceManager::get()->GetPluginManager();

        if(plugin_manager != NULL)
        {
            if(existing_profile_json.empty())
            {
                profile_json["plugins"] = plugin_manager->OnProfileSave();
            }
            else if(existing_profile_json.contains("plugins"))
            {
                std::vector<std::string> plugins_to_save;

                for(unsigned int plugin_idx = 0; plugin_idx < plugin_manager->GetPluginCount(); plugin_idx++)
                {
                    if(existing_profile_json["plugins"].contains(plugin_manager->GetPluginName(plugin_idx)))
                    {
                        plugins_to_save.push_back(plugin_manager->GetPluginName(plugin_idx));
                    }
                }

                profile_json["plugins"] = plugin_manager->OnProfileSave(plugins_to_save);
            }
        }

        return(SaveOrUploadProfile(profile_json, profile_name));
    }
    else
    {
        return(false);
    }
}

bool ProfileManager::SaveProfileCustom(std::string profile_name, std::vector<RGBController*> controllers, RGBColor base_color, bool base_color_enabled, std::vector<std::string> enabled_plugins)
{
    /*-----------------------------------------------------*\
    | If a name was entered, save the profile file          |
    \*-----------------------------------------------------*/
    if(profile_name != "")
    {
        /*-------------------------------------------------*\
        | Start filling in profile json data                |
        \*-------------------------------------------------*/
        nlohmann::json profile_json;

        profile_json["profile_version"] = OPENRGB_PROFILE_VERSION;
        profile_json["profile_name"]    = profile_name;

        /*-------------------------------------------------*\
        | Write base color data if enabled                  |
        \*-------------------------------------------------*/
        if(base_color_enabled)
        {
            profile_json["base_color"] = base_color;
        }

        /*-------------------------------------------------*\
        | Write controller data for each controller         |
        \*-------------------------------------------------*/
        for(std::size_t controller_index = 0; controller_index < controllers.size(); controller_index++)
        {
            /*---------------------------------------------*\
            | Read the controller data for this controller  |
            | into the profile json                         |
            \*---------------------------------------------*/
            profile_json["controllers"][controller_index] = RGBController::GetDeviceDescriptionJSON(controllers[controller_index]);
        }

        /*-------------------------------------------------*\
        | Get plugin profile data if the plugin manager is  |
        | available                                         |
        \*-------------------------------------------------*/
        if(enabled_plugins.size() > 0)
        {
            PluginManagerInterface* plugin_manager = ResourceManager::get()->GetPluginManager();

            if(plugin_manager != NULL)
            {
                profile_json["plugins"] = plugin_manager->OnProfileSave(enabled_plugins);
            }
        }

        return(SaveOrUploadProfile(profile_json, profile_name));
    }
    else
    {
        return(false);
    }
}

bool ProfileManager::SaveOrUploadProfile(const nlohmann::json& profile_json, const std::string& profile_name)
{
    ResourceManager* manager = ResourceManager::get();
    if(manager->IsLocalClient() && manager->GetLocalClient()->GetSupportsProfileManagerAPI())
    {
        try
        {
            return(manager->GetLocalClient()->ProfileManager_UploadProfile(profile_json.dump()));
        }
        catch(const std::exception& error)
        {
            LOG_ERROR("[%s] Could not serialize profile %s: %s", PROFILEMANAGER, profile_name.c_str(), error.what());
            return(false);
        }
    }

    return(SaveProfileFromJSON(profile_json));
}

bool ProfileManager::SaveProfileFromJSON(nlohmann::json profile_json)
{
    if(!profile_json.contains("profile_name") || !profile_json["profile_name"].is_string())
    {
        return(false);
    }

    std::string profile_filename = StringUtils::make_filename(profile_json["profile_name"]);
    if(profile_filename.empty()
    || !JsonUtils::WriteFileAtomically((profile_directory / filesystem::u8path(profile_filename + ".json")).u8string(), profile_json))
    {
        return(false);
    }

    UpdateProfileList();
    return(true);
}

bool ProfileManager::SaveProfileFromPlugin(std::string profile_name, std::string plugin_name, nlohmann::json plugin_data)
{
    /*-----------------------------------------------------*\
    | If a name was entered, save the profile file          |
    \*-----------------------------------------------------*/
    if(profile_name != "")
    {
        /*-------------------------------------------------*\
        | Start filling in profile json data                |
        \*-------------------------------------------------*/
        nlohmann::json profile_json;

        profile_json["profile_version"]         = OPENRGB_PROFILE_VERSION;
        profile_json["profile_name"]            = profile_name;
        profile_json["plugins"][plugin_name]    = plugin_data;

        return(SaveOrUploadProfile(profile_json, profile_name));
    }
    else
    {
        return(false);
    }
}

bool ProfileManager::SaveConfiguration()
{
    /*-----------------------------------------------------*\
    | A local client shares the configuration file with the |
    | local server, and the server saves it when it handles |
    | the request, so the client must not write over it     |
    \*-----------------------------------------------------*/
    if(ResourceManager::get()->IsLocalClient())
    {
        return(true);
    }

    return(SaveConfigurationWithLegacySizes({}));
}

bool ProfileManager::SaveConfigurationWithLegacySizes(const std::vector<RGBController*>& legacy_sizes)
{
    /*-----------------------------------------------------*\
    | Get the list of controllers from the resource manager |
    \*-----------------------------------------------------*/
    std::vector<RGBController *> controllers = ResourceManager::get()->GetRGBControllers();

    std::lock_guard<std::mutex> lock(configuration_save_mutex);

    /*-----------------------------------------------------*\
    | Open an output file in the profile directory          |
    \*-----------------------------------------------------*/
    filesystem::path profile_path = configuration_directory / "Configuration.json";

    /*-----------------------------------------------------*\
    | Start filling in profile json data                    |
    \*-----------------------------------------------------*/
    nlohmann::json profile_json;

    profile_json["profile_version"] = OPENRGB_PROFILE_VERSION;
    profile_json["profile_name"]    = "Controller Configuration";

    /*-----------------------------------------------------*\
    | Remote and virtual controllers are not saved, and     |
    | they are not evidence that a saved controller is      |
    | still present                                         |
    \*-----------------------------------------------------*/
    std::vector<RGBController *> local_controllers;

    for(std::size_t controller_index = 0; controller_index < controllers.size(); controller_index++)
    {
        if(controllers[controller_index]->GetFlags() & CONTROLLER_FLAG_REMOTE
        || controllers[controller_index]->GetFlags() & CONTROLLER_FLAG_VIRTUAL)
        {
            continue;
        }

        local_controllers.push_back(controllers[controller_index]);
    }

    /*-----------------------------------------------------*\
    | Write controller data for each controller             |
    \*-----------------------------------------------------*/
    std::size_t new_saved_controller_index = 0;

    for(std::size_t controller_index = 0; controller_index < local_controllers.size(); controller_index++)
    {
        bool save_controller = false;

        if(local_controllers[controller_index]->GetFlags() & CONTROLLER_FLAGS_MANUALLY_CONFIGURED)
        {
            save_controller = true;
        }

        for(unsigned int zone_index = 0; zone_index < local_controllers[controller_index]->GetZoneCount(); zone_index++)
        {
            if(local_controllers[controller_index]->GetZoneFlags(zone_index) & ZONE_FLAGS_MANUALLY_CONFIGURED)
            {
                save_controller = true;
                break;
            }
        }

        if(save_controller)
        {
            /*---------------------------------------------*\
            | Read the controller data for this controller  |
            | into the profile json if manually configured  |
            \*---------------------------------------------*/
            profile_json["controllers"][new_saved_controller_index] = RGBController::GetDeviceDescriptionJSON(local_controllers[controller_index]);
            new_saved_controller_index++;
        }
    }

    /*-----------------------------------------------------*\
    | Loop through the previously saved configuration and   |
    | add any controllers that were previously saved but    |
    | not in the current controllers list                   |
    \*-----------------------------------------------------*/
    std::vector<RGBController*> saved_controllers = manually_configured_rgb_controllers;
    for(RGBController* legacy : legacy_sizes)
    {
        auto same_controller = [legacy](RGBController* saved)
        {
            return(RGBController::CompareControllers(legacy, saved));
        };

        if(std::none_of(saved_controllers.begin(), saved_controllers.end(), same_controller))
        {
            saved_controllers.push_back(legacy);
        }
    }

    for(RGBController* saved : saved_controllers)
    {
        auto is_present = [saved](RGBController* local)
        {
            return(RGBController::CompareControllers(saved, local));
        };

        if(std::none_of(local_controllers.begin(), local_controllers.end(), is_present))
        {
            profile_json["controllers"][new_saved_controller_index++] = RGBController::GetDeviceDescriptionJSON(saved);
        }
    }

    if(!JsonUtils::WriteFileAtomically(profile_path.u8string(), profile_json))
    {
        return(false);
    }

    /*-----------------------------------------------------*\
    | Reinitialize manually configured controllers list     |
    \*-----------------------------------------------------*/
    const nlohmann::json committed = ReadProfileFileJSON(profile_path);
    if(committed != profile_json)
    {
        LOG_ERROR("[%s] Could not verify the saved controller configuration", PROFILEMANAGER);
        return(false);
    }

    manually_configured_rgb_controllers = GetControllerListFromProfileJson(committed);
    return(true);
}

void ProfileManager::SetActiveProfile(std::string profile_name)
{
    active_profile = profile_name;

    NetworkServer* server = ResourceManager::get()->GetServer();

    if(server)
    {
        server->SendRequest_ProfileManager_ActiveProfileChanged(active_profile);
    }

    SignalProfileManagerUpdate(PROFILEMANAGER_UPDATE_REASON_ACTIVE_PROFILE_CHANGED);
}

void ProfileManager::SetConfigurationDirectory(const filesystem::path& directory)
{
    configuration_directory = directory;
    profile_directory       = configuration_directory / filesystem::u8path("profiles");

    filesystem::create_directories(profile_directory);

    /*-----------------------------------------------------*\
    | Reload profile list                                   |
    \*-----------------------------------------------------*/
    UpdateProfileList();

    /*-----------------------------------------------------*\
    | Reinitialize manually configured controllers list     |
    \*-----------------------------------------------------*/
    manually_configured_rgb_controllers = GetControllerListFromSavedConfiguration();
}

void ProfileManager::MigrateLegacyProfiles()
{
    const bool local_client = ResourceManager::get()->IsLocalClient();
    std::vector<RGBController*> sizes_controllers;
    if(!local_client)
    {
        sizes_controllers = GetControllerListFromLegacyProfile("sizes", true);
    }
    if(!sizes_controllers.empty())
    {
        if(SaveConfigurationWithLegacySizes(sizes_controllers))
        {
            RenameLegacyProfile("sizes", true);
        }
        else
        {
            LOG_WARNING("[%s] Legacy sizes kept for a later conversion", PROFILEMANAGER);
        }

        for(RGBController* controller : sizes_controllers)
        {
            delete controller;
        }
    }

    for(const filesystem::directory_entry& entry : filesystem::directory_iterator(configuration_directory))
    {
        if(entry.path().extension() != ".orp")
        {
            continue;
        }

        const std::string profile_name = StringUtils::make_filename(entry.path().stem().u8string());
        const filesystem::path destination = profile_directory / filesystem::u8path(profile_name + ".json");
        if(filesystem::is_regular_file(destination)
        || std::find(profile_list.begin(), profile_list.end(), profile_name) != profile_list.end())
        {
            continue;
        }

        bool complete = false;
        std::vector<RGBController*> controllers = GetControllerListFromLegacyProfile(profile_name, false, &complete);
        if(!complete)
        {
            continue;
        }

        nlohmann::json converted = {{"profile_version", OPENRGB_PROFILE_VERSION}, {"profile_name", profile_name}};
        for(std::size_t idx = 0; idx < controllers.size(); idx++)
        {
            converted["controllers"][idx] = RGBController::GetDeviceDescriptionJSON(controllers[idx]);
            delete controllers[idx];
        }

        if(SaveOrUploadProfile(converted, profile_name) && ReadProfileJSON(profile_name) == converted)
        {
            RenameLegacyProfile(profile_name, false);
        }
        else
        {
            LOG_WARNING("[%s] Legacy profile %s kept for a later conversion", PROFILEMANAGER, profile_name.c_str());
        }
    }
}

void ProfileManager::SetProfileListFromDescription(unsigned int /*data_size*/, char * data_buf)
{
    unsigned int   data_ptr     = sizeof(unsigned int);
    unsigned short num_profiles = 0;

    /*-----------------------------------------------------*\
    | Clear the profile list                                |
    \*-----------------------------------------------------*/
    profile_list.clear();

    /*-----------------------------------------------------*\
    | Copy in num_profiles                                  |
    \*-----------------------------------------------------*/
    memcpy(&num_profiles, &data_buf[data_ptr], sizeof(num_profiles));
    data_ptr += sizeof(num_profiles);

    /*-----------------------------------------------------*\
    | Copy in profile names (size+data)                     |
    \*-----------------------------------------------------*/
    for(unsigned int i = 0; i < num_profiles; i++)
    {
        unsigned short name_len = 0;

        memcpy(&name_len, &data_buf[data_ptr], sizeof(name_len));
        data_ptr += sizeof(name_len);

        profile_list.push_back((char *)&data_buf[data_ptr]);
        data_ptr += name_len;
    }

    SignalProfileManagerUpdate(PROFILEMANAGER_UPDATE_REASON_PROFILE_LIST_UPDATED);
}

void ProfileManager::SignalProfileManagerUpdate(unsigned int update_reason)
{
    NetworkServer* server = ResourceManager::get()->GetServer();

    if(server)
    {
        server->SignalProfileManagerUpdate(update_reason);
    }

    ProfileManagerCallbackMutex.lock();

    for(std::size_t callback_idx = 0; callback_idx < ProfileManagerCallbacks.size(); callback_idx++)
    {
        ProfileManagerCallbacks[callback_idx](ProfileManagerCallbackArgs[callback_idx], update_reason);
    }

    ProfileManagerCallbackMutex.unlock();

    LOG_TRACE("[%s] ProfileManager update signalled: %d", PROFILEMANAGER, update_reason);
}

void ProfileManager::UpdateProfileList()
{
    if(ResourceManager::get()->IsLocalClient() && (ResourceManager::get()->GetLocalClient()->GetSupportsProfileManagerAPI()))
    {
        ResourceManager::get()->GetLocalClient()->ProfileManager_GetProfileList();
        active_profile = ResourceManager::get()->GetLocalClient()->ProfileManager_GetActiveProfile();

        SignalProfileManagerUpdate(PROFILEMANAGER_UPDATE_REASON_PROFILE_LIST_UPDATED);
    }
    else
    {
        profile_list.clear();

        /*-------------------------------------------------*\
        | Load profiles by looking for .json files in       |
        | profile directory                                 |
        \*-------------------------------------------------*/
        for(const filesystem::directory_entry &entry : filesystem::directory_iterator(profile_directory))
        {
            std::string filename = entry.path().filename().string();

            if(filename.find(".json") != std::string::npos)
            {
                LOG_INFO("[ProfileManager] Found file: %s attempting to validate header", filename.c_str());

                /*-----------------------------------------*\
                | Open input file in binary mode            |
                \*-----------------------------------------*/
                filesystem::path file_path = profile_directory;
                file_path.append(filename);

                nlohmann::json profile_json = ReadProfileFileJSON(file_path);

                if(!profile_json.empty() && profile_json.contains("profile_name"))
                {
                    profile_list.push_back(profile_json["profile_name"]);
                }
            }
        }

        /*---------------------------------------------------------*\
        | Sort the profiles list                                    |
        \*---------------------------------------------------------*/
        std::sort(profile_list.begin(), profile_list.end());

        SignalProfileManagerUpdate(PROFILEMANAGER_UPDATE_REASON_PROFILE_LIST_UPDATED);
    }
}

/*---------------------------------------------------------*\
| Private functions                                         |
\*---------------------------------------------------------*/
bool ProfileManager::LoadAutoProfile(std::string setting_name)
{
    /*-----------------------------------------------------*\
    | Read in profile manager settings and check for the    |
    | given setting name                                    |
    \*-----------------------------------------------------*/
    json        profilemanager_settings = ResourceManager::get()->GetSettingsManager()->GetSettings("ProfileManager");
    std::string profile_name;

    if(profilemanager_settings.contains(setting_name))
    {
        if(profilemanager_settings[setting_name].contains("name") && profilemanager_settings[setting_name].contains("enabled") && profilemanager_settings[setting_name]["enabled"] == true)
        {
            profile_name                = profilemanager_settings[setting_name]["name"];
        }
    }

    /*-----------------------------------------------------*\
    | Load the profile if it is valid                       |
    \*-----------------------------------------------------*/
    if(!profile_name.empty())
    {
        LOG_INFO("[%s] Loading %s: %s", PROFILEMANAGER, setting_name.c_str(), profile_name.c_str());

        return(LoadProfile(profile_name));
    }
    else
    {
        return(false);
    }
}

static bool ProfileModesMatch(const mode& saved, const mode& available)
{
    return(saved.name           == available.name
        && saved.flags          == available.flags
        && saved.speed_min      == available.speed_min
        && saved.speed_max      == available.speed_max
        && saved.brightness_min == available.brightness_min
        && saved.brightness_max == available.brightness_max
        && saved.colors_min     == available.colors_min
        && saved.colors_max     == available.colors_max);
}

bool ProfileManager::LoadControllerFromListWithOptions
    (
    std::vector<RGBController*>&    profile_controllers,
    RGBController*                  load_controller,
    bool                            load_configuration,
    bool                            load_state
    )
{
    for(std::size_t temp_index = 0; temp_index < profile_controllers.size(); temp_index++)
    {
        RGBController *profile_controller = profile_controllers[temp_index];

        /*---------------------------------------------------------*\
        | Do not compare location string for HID devices, as the    |
        | location string may change between runs as devices are    |
        | connected and disconnected. Also do not compare the I2C   |
        | bus number, since it is not persistent across reboots     |
        | on Linux - strip the I2C number and compare only address. |
        \*---------------------------------------------------------*/
        bool location_check;

        if(load_controller->GetLocation().find("HID: ") == 0)
        {
            location_check = true;
        }
        else if(load_controller->GetLocation().find("I2C: ") == 0)
        {
            std::size_t loc = load_controller->GetLocation().rfind(", ");
            if(loc == std::string::npos)
            {
                location_check = false;
            }
            else
            {
                std::string i2c_address = load_controller->GetLocation().substr(loc + 2);
                location_check = profile_controller->GetLocation().find(i2c_address) != std::string::npos;
            }
        }
        else
        {
            location_check = profile_controller->GetLocation() == load_controller->GetLocation();
        }

        /*-------------------------------------------------*\
        | Do not check zonedevice name if manually          |
        | configured                                        |
        \*-------------------------------------------------*/
        bool    check_device_name   = true;

        if((load_controller->GetFlags()    & CONTROLLER_FLAG_MANUALLY_CONFIGURED_NAME)
        || (profile_controller->GetFlags() & CONTROLLER_FLAG_MANUALLY_CONFIGURED_NAME))
        {
            check_device_name = false;
        }

        /*-------------------------------------------------*\
        | Test if saved controller data matches this        |
        | controller                                        |
        \*-------------------------------------------------*/
        if(                       (profile_controller->GetDeviceType()    == load_controller->GetDeviceType() )
         &&(!check_device_name || (profile_controller->GetName()          == load_controller->GetName()       ))
         &&                       (profile_controller->GetDescription()   == load_controller->GetDescription())
         &&                       (profile_controller->GetVersion()       == load_controller->GetVersion()    )
         &&                       (profile_controller->GetSerial()        == load_controller->GetSerial()     )
         &&                       (location_check                         == true                             ))
        {
            /*---------------------------------------------*\
            | Update device configuration if requested      |
            \*---------------------------------------------*/
            if(load_configuration)
            {
                unsigned int shared_limit = load_controller->GetSharedAddressableLEDLimit();
                std::vector<unsigned int> zone_order;

                if(shared_limit && profile_controller->GetZoneCount() == load_controller->GetZoneCount())
                {
                    std::vector<unsigned int> increases;
                    unsigned int total = 0;

                    for(unsigned int zone_idx = 0; zone_idx < load_controller->GetZoneCount(); zone_idx++)
                    {
                        const zone& saved_zone = profile_controller->zones[zone_idx];
                        unsigned int previous_size = load_controller->GetZoneLEDsCount(zone_idx);
                        unsigned int requested_size = previous_size;

                        if(load_controller->GetZoneFlags(zone_idx) & ZONE_FLAG_MANUALLY_CONFIGURABLE_SIZE)
                        {
                            if(saved_zone.leds_min == load_controller->GetZoneLEDsMin(zone_idx)
                            && saved_zone.leds_max == load_controller->GetZoneLEDsMax(zone_idx))
                            {
                                requested_size = (saved_zone.flags & ZONE_FLAG_MANUALLY_CONFIGURED_SIZE)
                                               ? saved_zone.leds_count : 0;
                            }

                            if(requested_size > shared_limit - total)
                            {
                                LOG_WARNING("[%s] %s: Configuration exceeds the shared ARGB limit of %u LEDs",
                                            PROFILEMANAGER, load_controller->GetName().c_str(), shared_limit);
                                return(false);
                            }

                            total += requested_size;
                        }

                        if(requested_size > previous_size)
                        {
                            increases.push_back(zone_idx);
                        }
                        else
                        {
                            zone_order.push_back(zone_idx);
                        }
                    }

                    zone_order.insert(zone_order.end(), increases.begin(), increases.end());
                }

                /*-----------------------------------------*\
                | Load device-specific configuration        |
                \*-----------------------------------------*/
                nlohmann::json configuration_json;
                JsonUtils::JsonParse(profile_controller->configuration, configuration_json);

                load_controller->ConfigureDevice(profile_controller->flags, profile_controller->display_name);
                load_controller->SetDeviceSpecificConfiguration(configuration_json["configuration"]);

                /*-----------------------------------------*\
                | Load zone configuration                   |
                \*-----------------------------------------*/
                if(profile_controller->zones.size() == load_controller->zones.size())
                {
                    if(zone_order.empty())
                    {
                        for(unsigned int zone_idx = 0; zone_idx < profile_controller->zones.size(); zone_idx++)
                        {
                            zone_order.push_back(zone_idx);
                        }
                    }

                    for(unsigned int zone_idx : zone_order)
                    {
                        bool    check_zone_name = true;
                        bool    check_zone_type = true;

                        /*---------------------------------*\
                        | Do not check zone name if         |
                        | manually configured               |
                        \*---------------------------------*/
                        if((profile_controller->GetZoneFlags(zone_idx) & ZONE_FLAG_MANUALLY_CONFIGURED_NAME)
                        || (load_controller->GetZoneFlags(zone_idx) & ZONE_FLAG_MANUALLY_CONFIGURABLE_NAME))
                        {
                            check_zone_name = false;
                        }

                        /*---------------------------------*\
                        | Do not check zone type if         |
                        | manually configured               |
                        \*---------------------------------*/
                        if((profile_controller->GetZoneFlags(zone_idx) & ZONE_FLAG_MANUALLY_CONFIGURED_TYPE)
                        || (load_controller->GetZoneFlags(zone_idx) & ZONE_FLAG_MANUALLY_CONFIGURABLE_TYPE))
                        {
                            check_zone_type = false;
                        }

                        if((!check_zone_name || (profile_controller->GetZoneName(zone_idx)      == load_controller->GetZoneName(zone_idx)     ))
                        && (!check_zone_type || (profile_controller->GetZoneType(zone_idx)      == load_controller->GetZoneType(zone_idx)     ))
                        &&                      (profile_controller->GetZoneLEDsMin(zone_idx)   == load_controller->GetZoneLEDsMin(zone_idx)  )
                        &&                      (profile_controller->GetZoneLEDsMax(zone_idx)   == load_controller->GetZoneLEDsMax(zone_idx)  ))
                        {
                            load_controller->ConfigureZone(zone_idx, profile_controller->zones[zone_idx]);

                            if(profile_controller->GetZoneFlags(zone_idx) & ZONE_FLAG_MANUALLY_CONFIGURED_SEGMENTS)
                            {
                                load_controller->zones[zone_idx].segments.clear();

                                for(unsigned int segment_idx = 0; segment_idx < (unsigned int)profile_controller->zones[zone_idx].segments.size(); segment_idx++)
                                {
                                    load_controller->zones[zone_idx].segments.push_back(profile_controller->zones[zone_idx].segments[segment_idx]);
                                }
                            }
                        }

                        load_controller->SetDeviceSpecificZoneConfiguration(zone_idx, configuration_json["zones"][zone_idx]["configuration"]);
                    }
                }
            }

            /*---------------------------------------------*\
            | Update settings if requested                  |
            \*---------------------------------------------*/
            if(load_state)
            {
                int selected_mode = -1;
                bool refresh_mode = false;
                bool has_modes = false;
                bool restore_colors = false;
                bool exclusive_mode = false;
                {
                    std::unique_lock<std::shared_mutex> lock(load_controller->AccessMutex);
                    const auto& saved_modes = profile_controller->modes;
                    auto& available_modes = load_controller->modes;
                    has_modes = !available_modes.empty();
                    const int saved_active = profile_controller->active_mode;
                    const int current_active = load_controller->active_mode;

                    for(std::size_t idx = 0; idx < available_modes.size(); idx++)
                    {
                        mode& available = available_modes[idx];
                        auto matches = [&available](const mode& saved) { return(ProfileModesMatch(saved, available)); };
                        auto saved = std::find_if(saved_modes.begin(), saved_modes.end(), matches);

                        if(saved == saved_modes.end()
                        || std::find_if(saved + 1, saved_modes.end(), matches) != saved_modes.end()
                        || std::count_if(available_modes.begin(), available_modes.end(), [&saved](const mode& candidate)
                           {
                               return(ProfileModesMatch(*saved, candidate));
                           }) != 1)
                        {
                            continue;
                        }

                        available.speed      = saved->speed;
                        available.brightness = saved->brightness;
                        available.direction  = saved->direction;
                        available.color_mode = saved->color_mode;
                        available.colors     = saved->colors;
                        refresh_mode = refresh_mode || static_cast<int>(idx) == current_active;

                        if(saved_active >= 0 && static_cast<std::size_t>(saved_active) < saved_modes.size()
                        && saved == saved_modes.begin() + saved_active)
                        {
                            selected_mode = static_cast<int>(idx);
                        }
                    }

                    const int retained_mode = selected_mode >= 0 ? selected_mode : current_active;
                    if(retained_mode >= 0 && static_cast<std::size_t>(retained_mode) < available_modes.size())
                    {
                        exclusive_mode = available_modes[retained_mode].flags & MODE_FLAG_REQUIRES_ENTIRE_DEVICE;
                    }

                    restore_colors = profile_controller->colors.size() == load_controller->colors.size();
                    if(restore_colors)
                    {
                        std::copy(profile_controller->colors.begin(), profile_controller->colors.end(), load_controller->colors.begin());
                    }
                }

                if(selected_mode >= 0)
                {
                    load_controller->SetActiveMode(selected_mode);
                }
                else
                {
                    if(has_modes)
                    {
                        LOG_WARNING("[%s] %s: Saved active mode is unavailable or incompatible",
                                    PROFILEMANAGER, load_controller->GetName().c_str());
                    }

                    if(refresh_mode)
                    {
                        load_controller->UpdateMode();
                    }
                }

                if(restore_colors)
                {
                    load_controller->UpdateLEDs();
                }

                /*-----------------------------------------*\
                | If zone mode list matches, load all zone  |
                | modes                                     |
                \*-----------------------------------------*/
                if(profile_controller->GetZoneCount() == load_controller->GetZoneCount())
                {
                    for(unsigned int zone_idx = 0; zone_idx < profile_controller->GetZoneCount(); zone_idx++)
                    {
                        if((profile_controller->GetZoneName(zone_idx)      == load_controller->GetZoneName(zone_idx)     )
                         &&(profile_controller->GetZoneType(zone_idx)      == load_controller->GetZoneType(zone_idx)     )
                         &&(profile_controller->GetZoneLEDsMin(zone_idx)   == load_controller->GetZoneLEDsMin(zone_idx)  )
                         &&(profile_controller->GetZoneLEDsMax(zone_idx)   == load_controller->GetZoneLEDsMax(zone_idx)  )
                         &&(profile_controller->GetZoneModeCount(zone_idx) == load_controller->GetZoneModeCount(zone_idx)))
                        {
                            for(unsigned int mode_index = 0; mode_index < profile_controller->GetZoneModeCount(zone_idx); mode_index++)
                            {
                                if((profile_controller->GetZoneModeName(zone_idx, mode_index)          == load_controller->GetZoneModeName(zone_idx, mode_index)         )
                                 &&(profile_controller->GetZoneModeFlags(zone_idx, mode_index)         == load_controller->GetZoneModeFlags(zone_idx, mode_index)        )
                                 &&(profile_controller->GetZoneModeSpeedMin(zone_idx, mode_index)      == load_controller->GetZoneModeSpeedMin(zone_idx, mode_index)     )
                                 &&(profile_controller->GetZoneModeSpeedMax(zone_idx, mode_index)      == load_controller->GetZoneModeSpeedMax(zone_idx, mode_index)     )
                                 &&(profile_controller->GetZoneModeBrightnessMin(zone_idx, mode_index) == load_controller->GetZoneModeBrightnessMin(zone_idx, mode_index))
                                 &&(profile_controller->GetZoneModeBrightnessMax(zone_idx, mode_index) == load_controller->GetZoneModeBrightnessMax(zone_idx, mode_index))
                                 &&(profile_controller->GetZoneModeColorsMin(zone_idx, mode_index)     == load_controller->GetZoneModeColorsMin(zone_idx, mode_index)    )
                                 &&(profile_controller->GetZoneModeColorsMax(zone_idx, mode_index)     == load_controller->GetZoneModeColorsMax(zone_idx, mode_index)    ))
                                {
                                    load_controller->zones[zone_idx].modes[mode_index].speed        = profile_controller->zones[zone_idx].modes[mode_index].speed;
                                    load_controller->zones[zone_idx].modes[mode_index].brightness   = profile_controller->zones[zone_idx].modes[mode_index].brightness;
                                    load_controller->zones[zone_idx].modes[mode_index].direction    = profile_controller->zones[zone_idx].modes[mode_index].direction;
                                    load_controller->zones[zone_idx].modes[mode_index].color_mode   = profile_controller->zones[zone_idx].modes[mode_index].color_mode;

                                    load_controller->zones[zone_idx].modes[mode_index].colors.resize(profile_controller->zones[zone_idx].modes[mode_index].colors.size());

                                    for(unsigned int mode_color_index = 0; mode_color_index < profile_controller->GetZoneModeColorsCount(zone_idx, mode_index); mode_color_index++)
                                    {
                                        load_controller->zones[zone_idx].modes[mode_index].colors[mode_color_index] = profile_controller->zones[zone_idx].modes[mode_index].colors[mode_color_index];
                                    }
                                }
                            }

                            if(!exclusive_mode)
                            {
                                load_controller->SetZoneActiveMode(zone_idx, profile_controller->GetZoneActiveMode(zone_idx));
                            }
                        }
                    }
                }
            }

            return(true);
        }
    }

    /*-----------------------------------------------------*\
    | If no saved controller state in the profile matched   |
    | this controller, apply the base color if it is        |
    | enabled                                               |
    \*-----------------------------------------------------*/
    if(load_state && active_base_color_enabled)
    {
        load_controller->SetCustomMode();

        if(load_controller->GetModeColorMode(load_controller->GetActiveMode()) == MODE_COLORS_PER_LED)
        {
            load_controller->SetAllColors(active_base_color);
            load_controller->UpdateLEDs();
        }
        else if(load_controller->GetModeColorMode(load_controller->GetActiveMode()) == MODE_COLORS_MODE_SPECIFIC)
        {
            load_controller->SetModeColor(load_controller->GetActiveMode(), 0, active_base_color);
            load_controller->UpdateMode();
        }
    }

    return(false);
}

bool ProfileManager::LoadProfileWithOptions
    (
    std::string     profile_name,
    bool            load_configuration,
    bool            load_state
    )
{
    /*-------------------------------------------------*\
    | Get JSON data for given profile name              |
    \*-------------------------------------------------*/
    nlohmann::json profile_json = ReadProfileJSON(profile_name);

    /*-------------------------------------------------*\
    | Stop here if the profile could not be read.       |
    | Carrying on would clear the active profile and    |
    | send an empty profile to connected clients.       |
    \*-------------------------------------------------*/
    if(profile_json.empty())
    {
        LOG_WARNING("[%s] Profile not found or empty, nothing to load: %s", PROFILEMANAGER, profile_name.c_str());

        return(false);
    }

    /*-------------------------------------------------*\
    | Clear stored active profile data                  |
    \*-------------------------------------------------*/
    std::vector active_rgb_controllers_copy = active_rgb_controllers;

    active_base_color_enabled               = false;
    active_base_color                       = 0;
    active_rgb_controllers.clear();

    for(unsigned int controller_idx = 0; controller_idx < active_rgb_controllers_copy.size(); controller_idx++)
    {
        delete active_rgb_controllers_copy[controller_idx];
    }

    /*-------------------------------------------------*\
    | Load the controller state data for this profile   |
    | into the active profile data                      |
    \*-------------------------------------------------*/
    active_rgb_controllers = GetControllerListFromProfileJson(profile_json);

    /*-------------------------------------------------*\
    | Load the base color data for this profile into    |
    | the active profile data                           |
    \*-------------------------------------------------*/
    if(profile_json.contains("base_color"))
    {
        active_base_color           = profile_json["base_color"];
        active_base_color_enabled   = true;
    }
    else
    {
        active_base_color           = 0;
        active_base_color_enabled   = false;
    }

    /*-------------------------------------------------*\
    | Signal that a profile is about to load            |
    \*-------------------------------------------------*/
    PluginManagerInterface* plugin_manager = ResourceManager::get()->GetPluginManager();

    if(plugin_manager != NULL)
    {
        plugin_manager->OnProfileAboutToLoad();
    }

    NetworkServer* server = ResourceManager::get()->GetServer();

    if(server)
    {
        server->ProfileManager_ProfileAboutToLoad();
    }

    /*-------------------------------------------------*\
    | Get the list of controllers from the resource     |
    | manager                                           |
    \*-------------------------------------------------*/
    std::vector<RGBController *> controllers = ResourceManager::get()->GetRGBControllers();

    /*-------------------------------------------------*\
    | Loop through all controllers.  For each           |
    | controller, search all saved controllers until a  |
    | match is found                                    |
    \*-------------------------------------------------*/
    for(std::size_t controller_index = 0; controller_index < controllers.size(); controller_index++)
    {
        LoadControllerFromListWithOptions(active_rgb_controllers, controllers[controller_index], load_configuration, load_state);
    }

    /*-------------------------------------------------*\
    | Get plugin profile data                           |
    \*-------------------------------------------------*/
    if(plugin_manager != NULL && profile_json.contains("plugins"))
    {
        plugin_manager->OnProfileLoad(profile_json["plugins"]);
    }

    /*-------------------------------------------------*\
    | Notify local client                               |
    \*-------------------------------------------------*/
    if(server)
    {
        server->SendRequest_ProfileManager_ProfileLoaded(profile_json.dump());
    }

    /*-------------------------------------------------*\
    | Update active profile                             |
    \*-------------------------------------------------*/
    SetActiveProfile(profile_name);

    if(server)
    {
        server->SendRequest_ProfileManager_ActiveProfileChanged(active_profile);
    }

    return(true);
}

nlohmann::json ProfileManager::ReadProfileFileJSON(filesystem::path profile_filepath)
{
    std::ifstream   profile_file(profile_filepath, std::ios::in);
    nlohmann::json  profile_json;

    /*-------------------------------------------------*\
    | Read settings into JSON store                     |
    \*-------------------------------------------------*/
    if(profile_file)
    {
        try
        {
            profile_file >> profile_json;
        }
        catch(const std::exception& e)
        {
            /*-----------------------------------------*\
            | If an exception was caught, that means    |
            | the JSON parsing failed.  Clear out any   |
            | data in the store as it is corrupt.  We   |
            | could attempt a reload for backup         |
            | location                                  |
            \*-----------------------------------------*/
            LOG_ERROR("[ProfileManager] JSON parsing failed: %s", e.what());

            profile_json.clear();
        }
    }

    profile_file.close();

    return(profile_json);
}

void ProfileManager::RenameLegacyProfile(std::string profile_name, bool sizes)
{
    /*-----------------------------------------------------*\
    | Rename legacy profile file with the .bak extension    |
    | so it does not get re-migrated on subsequent startups |
    \*-----------------------------------------------------*/
    filesystem::path profile_filename = configuration_directory / StringUtils::make_filename(profile_name);

    if(sizes)
    {
        profile_filename.concat(".ors");
    }
    else
    {
        profile_filename.concat(".orp");
    }

    filesystem::path profile_bak_filename = profile_filename;
    profile_bak_filename.concat(".bak");

    QFile source(QString::fromUtf8(profile_filename.u8string().c_str()));
    if(!source.rename(QString::fromUtf8(profile_bak_filename.u8string().c_str())))
    {
        LOG_WARNING("[%s] Could not archive legacy profile %s: %s", PROFILEMANAGER, profile_filename.string().c_str(),
                    source.errorString().toUtf8().constData());
    }
    else
    {
        LOG_INFO("[%s] Renamed legacy profile %s to %s", PROFILEMANAGER, profile_filename.string().c_str(), profile_bak_filename.string().c_str());
    }
}
