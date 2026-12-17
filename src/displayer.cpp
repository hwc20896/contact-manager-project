#include "displayer.hpp"

#include "contact-manager.hpp"
#include "common/logger.hpp"

#include "pages/insert.hpp"
#include "pages/list.hpp"

Displayer::Displayer(const fs::path& csvPath)
    : csvPath_(csvPath), currentPage_(nullptr), contactManager_(std::make_unique<ContactManager>(csvPath, terminal_))
{}

Displayer::~Displayer() = default;

void Displayer::run() {
    this->navigateTo(Constants::Menu::List);

    while (true) {
        terminal_.clearAll();
        currentPage_->render(*contactManager_, terminal_);

        terminal_.waitForKey();

        const Key keyPress = terminal_.readKey();
        const auto nav = currentPage_->handleInput(keyPress, *contactManager_, terminal_);

        //  We don't need to switch page
        if (!nav) continue;
        //  The user decides to exit
        if (!nav->target) {
            Logger::instance().log(LogLevel::INFO,"Quitting...");
            break;
        }
        this->navigateTo(nav->target.value(), nav->message, nav->color);
    }
}

void Displayer::navigateTo(const Constants::Menu menu, const std::string_view message, const std::string_view color) {
    currentMenu_ = menu;
    switch (menu) {
        case Constants::Menu::Insert: {
            Logger::instance().log(LogLevel::INFO, "Navigating to Insert...");
            currentPage_ = std::make_unique<Pages::InsertPage>();
            break;
        }
        case Constants::Menu::List: {
            Logger::instance().log(LogLevel::INFO, "Navigating to List...");
            currentPage_ = std::make_unique<Pages::ListPage>();
            break;
        }
        default:
            return;
    }
    currentPage_->onEnter(message, color);
}

