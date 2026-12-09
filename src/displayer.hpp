#pragma once

#include <filesystem>
#include <memory>

#include "terminal.hpp"
#include "pages/ipage.hpp"

namespace fs = std::filesystem;

class ContactManager;

class Displayer final {
    public:
        explicit Displayer(const fs::path& csvPath);
        ~Displayer();

        Displayer(const Displayer&) = delete;
        Displayer& operator=(const Displayer&) = delete;

        void run();

    private:
        void navigateTo(Constants::Menu menu, std::string_view message = {}, std::string_view color = {});

        //  Should this be put here?
        void saveCSV();
        void saveTemporary();

        fs::path csvPath_;
        Constants::Menu currentMenu_ = Constants::Menu::Option;

        Terminal terminal_;
        std::unique_ptr<Pages::IPage> currentPage_;
        std::unique_ptr<ContactManager> contactManager_;
};
