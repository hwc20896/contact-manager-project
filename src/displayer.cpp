#include "displayer.hpp"

#include "contact-manager.hpp"

#include "pages/option.hpp"
#include "pages/insert.hpp"

Displayer::Displayer(const fs::path& csvPath)
    : csvPath_(csvPath), currentPage_(nullptr), contactManager_(std::make_unique<ContactManager>(csvPath))
{}

Displayer::~Displayer() = default;

void Displayer::run() {
    this->navigateTo(Constants::Menu::Option);

    while (true) {
        terminal_.clearAll();
        currentPage_->render(terminal_);

        if (!terminal_.waitForKey()) {
            break;
        }

        const Key keyPress = terminal_.readKey();
        const auto nav = currentPage_->handleInput(keyPress, *contactManager_, terminal_);

        //  We don't need to switch page
        if (!nav) continue;
        //  The user decides to exit
        if (!nav->target) {
            terminal_.info("Quitting...");
            break;
        }
        this->navigateTo(nav->target.value(), nav->message, nav->color);
    }
}

void Displayer::navigateTo(const Constants::Menu menu, const std::string_view message, const std::string_view color) {
    currentMenu_ = menu;
    switch (menu) {
        case Constants::Menu::Option: {
            terminal_.info("Navigating to Option...");
            currentPage_ = std::make_unique<Pages::OptionPage>();
            currentPage_->onEnter(message, color);
            break;
        }
        case Constants::Menu::Insert: {
            terminal_.info("Navigating to Insert...");
            currentPage_ = std::make_unique<Pages::InsertPage>();
            currentPage_->onEnter(message, color);
            break;
        }
        default:
            break;
    }
}

