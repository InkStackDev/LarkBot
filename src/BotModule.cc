#include "BotModule.h"

#include <Chen/Application.hpp>
#include <Chen/Log/Log.hpp>

#include <memory>

#include "./rpc/HubClient.hpp"
#include "./servlets/GithubWebHook.hpp"
#include "./tasks/MealReminder.hpp"

namespace bot {

static chen::Logger::ptr logger = LOG_NAME("bot");

BotModule::BotModule()
    : Module("BotModule", "1.0.0", "")
{
}

void BotModule::onBeforeArgsParse(int argc, char** argv)
{
    INFO(logger) << "onBeforeArgsParse";
}

void BotModule::onAfterArgsParse(int argc, char** argv)
{
    INFO(logger) << "onAfterArgsParse";
}

bool BotModule::onLoad()
{
    INFO(logger) << "onLoad";

    return true;
}

bool BotModule::onUnload()
{
    INFO(logger) << "onUnload";

    MealReminderMgr::GetInstance()->stop();
    HubClient::Shutdown();

    return true;
}

bool BotModule::onServerReady()
{
    INFO(logger) << "onServerReady";

    std::vector<chen::TcpServer::ptr> all_servers;
    chen::Application::GetInstance()->getAllServers(all_servers);

    std::vector<chen::http::HttpServer::ptr> http_servers;
    for (auto& server : all_servers) {
        if (auto hs = std::dynamic_pointer_cast<chen::http::HttpServer>(server)) {
            http_servers.push_back(hs);
        }
    }

    if (http_servers.empty()) {
        ERROR(LOG_ROOT()) << "No HTTP server found";
        return false;
    }

    INFO(logger) << "registerServlets";

    for (auto& hs : http_servers) {
        auto dp = hs->getServletDispatch();
        ASSERT_RET(dp, false);

        dp->addServlet("/api/v1/github_webhook", std::make_shared<GithubWebHook>());
    }

    HubClient::Init();

    return true;
}

bool BotModule::onServerUp()
{
    INFO(logger) << "onServerUp";

    MealReminderMgr::GetInstance()->start();

    return true;
}

bool BotModule::onDeactivate()
{
    INFO(logger) << "onDeactivate";

    MealReminderMgr::GetInstance()->stop();
    HubClient::Shutdown();

    return true;
}

void BotModule::onTick()
{
    HubClient::Tick();
}

uint64_t BotModule::getTickIntervalMs()
{
    return 5000;
}

} // namespace bot

extern "C" {

chen::Module* CreateModule()
{
    chen::Module* module = new bot::BotModule;
    return module;
}

void DestroyModule(chen::Module* module)
{
    delete module;
}
}