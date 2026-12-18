#include "displayer.hpp"

#include "contact-manager.hpp"
#include "common/logger.hpp"

#include "pages/insert.hpp"
#include "pages/list.hpp"
#include "pages/detail.hpp"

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
        this->navigateTo(nav->target.value(), nav->message, nav->color, nav->subjectID);
    }
}

void Displayer::navigateTo(const Constants::Menu menu, const std::string_view message, const std::string_view color, const int subjectID) {
    currentMenu_ = menu;
    switch (menu) {
        case Constants::Menu::Insert: {
            Logger::instance().log(LogLevel::INFO, "Navigating to Insert...");
            currentPage_ = std::make_unique<Pages::InsertPage>();
            break;
        }
        case Constants::Menu::Edit: {
            Logger::instance().log(LogLevel::INFO, "Navigating to Edit...");
            const auto target = contactManager_->getContactVerbose(subjectID);
            if (!target) {
                Logger::instance().log(LogLevel::WARNING, "Contact {} not found; returning to the list.", subjectID);
                currentMenu_ = Constants::Menu::List;
                currentPage_ = std::make_unique<Pages::ListPage>();
                break;
            }
            auto page = std::make_unique<Pages::InsertPage>();
            page->beginEdit(target->id, target->contact);
            currentPage_ = std::move(page);
            break;
        }
        case Constants::Menu::List: {
            Logger::instance().log(LogLevel::INFO, "Navigating to List...");
            currentPage_ = std::make_unique<Pages::ListPage>();
            break;
        }
        case Constants::Menu::Detail: {
            Logger::instance().log(LogLevel::INFO, "Navigating to Detail...");
            currentPage_ = std::make_unique<Pages::DetailPage>(subjectID);
            break;
        }
        default:
            return;
    }
    currentPage_->onEnter(message, color);
}

