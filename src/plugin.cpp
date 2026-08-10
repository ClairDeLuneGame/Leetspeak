#include "Books.h"
#include "Messages.h"
#include "Subtitles.h"
#include "Translator.h"

#include <SimpleIni.h>
#include <spdlog/sinks/basic_file_sink.h>

namespace
{
    void InitLog()
    {
        auto path = SKSE::log::log_directory();
        if (!path) {
            return;
        }

        *path /= std::format("{}.log", SKSE::PluginDeclaration::GetSingleton()->GetName());

        auto log = std::make_shared<spdlog::logger>(
            "log", std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(), true));
        log->set_level(spdlog::level::info);
        log->flush_on(spdlog::level::info);

        spdlog::set_default_logger(std::move(log));
        spdlog::set_pattern("[%H:%M:%S.%e] [%l] %v");
    }

    struct Settings
    {
        Leet::Level              level = Leet::Level::Light;
        std::vector<std::string> skipMenus{ "RaceSex Menu", "ScreenArcherMenu" };
    };

    std::vector<std::string> SplitList(std::string_view a_list)
    {
        std::vector<std::string> out;

        while (!a_list.empty()) {
            const auto comma = a_list.find(',');
            auto       item = a_list.substr(0, comma);

            const auto first = item.find_first_not_of(" \t");
            const auto last = item.find_last_not_of(" \t");
            if (first != std::string_view::npos) {
                out.emplace_back(item.substr(first, last - first + 1));
            }

            if (comma == std::string_view::npos) {
                break;
            }
            a_list.remove_prefix(comma + 1);
        }

        return out;
    }

    Settings ReadSettings()
    {
        Settings settings;

        // Relative to the game folder, which is the working directory. Going
        // through the virtual Data folder is what makes this work under MO2.
        const auto path = std::format("Data/SKSE/Plugins/{}.ini",
                                      SKSE::PluginDeclaration::GetSingleton()->GetName());

        CSimpleIniA ini;
        ini.SetUnicode();

        if (ini.LoadFile(path.c_str()) < 0) {
            logger::warn("No {}, using defaults", path);
            return settings;
        }

        settings.level = Leet::ParseLevel(ini.GetValue("General", "Level", "Light"), settings.level);

        if (auto menus = SplitList(ini.GetValue("General", "SkipMenus", "")); !menus.empty()) {
            settings.skipMenus = std::move(menus);
        }

        return settings;
    }

    void OnMessage(SKSE::MessagingInterface::Message* a_message)
    {
        // Scaleform is up, and the plugins that swap the translator do it from
        // the BSScaleformManager constructor, which has already run.
        if (a_message->type == SKSE::MessagingInterface::kDataLoaded) {
            const auto settings = ReadSettings();
            const auto level = settings.level;
            logger::info("Level = {}", Leet::ToString(level));

            // Once for every hook. Calling this again would free the block the
            // earlier ones are living in.
            if (level != Leet::Level::Off) {
                SKSE::AllocTrampoline(128);
            }

            Translator::Install(level, settings.skipMenus);
            Subtitles::Install(level);
            Books::Install(level);
            Messages::Install(level);
        }
    }
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
    SKSE::Init(a_skse);
    InitLog();

    const auto* plugin = SKSE::PluginDeclaration::GetSingleton();
    logger::info("{} {}", plugin->GetName(), plugin->GetVersion());

    SKSE::GetMessagingInterface()->RegisterListener(OnMessage);
    return true;
}
