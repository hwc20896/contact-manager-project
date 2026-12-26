/**
 *  @file displayer.hpp
 *  @brief Contains the definition of the Displayer class.
 */

#pragma once

#include <filesystem>
#include <memory>

#include "terminal.hpp"
#include "pages/ipage.hpp"

namespace fs = std::filesystem;

class ContactManager;

/**
 *  @class Displayer
 *  @brief Handles the display and user interaction in the application.
 */
class Displayer final {
    public:
        /**
         *  @brief Constructs a Displayer object.
         *  @param csvPath The path to the CSV file.
         */
        explicit Displayer(const fs::path& csvPath);
        ~Displayer();

        //  Since this class owns an instance of std::unique_ptr, it cannot be copied or assigned.
        Displayer(const Displayer&) = delete;
        Displayer& operator=(const Displayer&) = delete;

        /**
         *  @brief Runs the displayer.
         */
        void run();

    private:
        void navigateTo(Constants::Menu menu, std::string_view message = {}, std::string_view color = {}, int subjectID = 0);

        fs::path csvPath_;
        Constants::Menu currentMenu_ = Constants::Menu::List;

        Terminal terminal_;
        std::unique_ptr<Pages::IPage> currentPage_;
        std::unique_ptr<ContactManager> contactManager_;
};
