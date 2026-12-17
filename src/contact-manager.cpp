#include "contact-manager.hpp"

#include <cmath>
#include <fstream>
#include <filesystem>
#include <print>
#include <algorithm>
#include <ranges>
#include <stacktrace>

#include "terminal.hpp"
#include "common/logger.hpp"
#include "utils/constants.hpp"
#include "utils/functions.hpp"
#include "utils/text.hpp"

namespace fs = std::filesystem;

BEGIN_NAMESPACE()
constexpr int RecoveryBoxWidth = 70;

//  Pads `plain` to the box width; `styled` may carry ANSI colors.
std::string boxLine(const std::string_view plain, const std::string_view styled) {
    const int pad = std::max(0, RecoveryBoxWidth - Text::displayWidth(plain));
    return std::format("│ {}{} │", styled, std::string(static_cast<std::size_t>(pad), ' '));
}

std::string repeat(const std::string_view unit, const int times) {
    std::string out;
    out.reserve(unit.size() * static_cast<std::size_t>(times));
    for (int i = 0; i < times; ++i) {
        out += unit;
    }
    return out;
}
END_NAMESPACE

ContactManager::ContactManager(const fs::path& filePath, Terminal& terminal)
: filePath(filePath), tempPath(fs::path(filePath).concat(".tmp")) {
    //  CREATE TABLE IF NOT EXISTS contacts AS SELECT * FROM 'contacts.csv';
    //  Every mutation refreshes `tempPath`; a leftover snapshot on startup means
    //  the previous run never reached the destructor (i.e. it did not exit normally).
    fs::path sourcePath = filePath;
    if (fs::exists(tempPath)) {
        if (promptRecovery(terminal)) {
            Logger::instance().log(LogLevel::WARNING, "Recovering contacts from '{}'.", tempPath.string());
            sourcePath = tempPath;
        }
        else {
            std::error_code ec;
            fs::remove(tempPath, ec);
            if (ec) {
                Logger::instance().log(LogLevel::WARNING, "Failed to discard '{}': {}", tempPath.string(), ec.message());
            }
            else {
                Logger::instance().log(LogLevel::WARNING, "Discarded recovery snapshot '{}'.", tempPath.string());
            }
        }
    }

    if (!fs::exists(sourcePath)) {
        Logger::instance().log(LogLevel::WARNING, "'{}' does not exist. Creating a new one.", filePath.string());
        return;
    }

    loading = true;
    std::ifstream file(sourcePath);
    std::string record;

    while (std::getline(file, record)) {
        if (record.empty()) continue;

        auto parsed = Contact::fromRecord(record);
        if (!parsed) {
            Logger::instance().log(LogLevel::WARNING, "Skipping malformed record: {}, error code: {}", record, std::to_underlying(parsed.error()));
            continue;
        }
        if (auto added = addContact(parsed.value()); !added) {
            Logger::instance().log(LogLevel::ERROR, "Invalid contact: {}", record);
        }
    }
    loading = false;
}

ContactManager::~ContactManager() {
    Logger::instance().log(LogLevel::INFO, "Saving contacts to {}", filePath.string());

    //  Commit the final snapshot: the rename updates the CSV and removes the temp file.
    if (!writeTempSnapshot()) {
        Logger::instance().log(LogLevel::ERROR, "Save failed: unable to write the recovery snapshot.");
        return;
    }

    std::error_code ec;
    fs::rename(tempPath, filePath, ec);
    if (ec) {
        Logger::instance().log(LogLevel::ERROR, "Save failed: {}", ec.message());
    }
}

bool ContactManager::writeTempSnapshot() const {
    std::ofstream file(tempPath, std::ios::trunc);
    if (!file) {
        Logger::instance().log(LogLevel::ERROR, "Unable to open '{}' for writing.", tempPath.string());
        return false;
    }

    for (const auto& contact : contacts) {
        file << contact << '\n';
    }
    file.flush();

    if (!file) {
        Logger::instance().log(LogLevel::ERROR, "Failed while writing '{}'.", tempPath.string());
        return false;
    }
    return true;
}

bool ContactManager::promptRecovery(Terminal& terminal) const {
    using namespace Constants::ANSIEscapes;

    const auto fileName = filePath.filename().string(), tempName = tempPath.filename().string();

    constexpr auto warningLine = "Previous session did not exit normally.";
    const auto warningStyled = std::format("{}{}{}", ColorYellow, warningLine, Reset);
    const auto snapshotLine = std::format("Recovery snapshot found: {}", tempName);
    const auto questionLine = std::format("Adopt the recovered data, or discard it and load {}?", fileName);

    bool adopt = true;
    while (true) {
        constexpr auto hintLine = "[ < / > ] Choose    [Enter] Confirm    [Esc] Discard";
        const auto adoptPlain = adopt ? "[ Adopt ]" : "  Adopt  ";
        const auto discardPlain = adopt ? "  Discard  " : "[ Discard ]";
        const auto optionsPlain = std::format("{}      {}", adoptPlain, discardPlain);
        const auto optionsStyled = std::format("{}{}{}      {}{}{}",
            adopt ? ColorGreen : "", adoptPlain, adopt ? Reset : "",
            adopt ? "" : ColorGreen, discardPlain, adopt ? "" : Reset
        );

        terminal.clearAll();
        terminal.println("{}", "╭" + repeat("─", RecoveryBoxWidth + 2) + "╮");
        terminal.println("{}", boxLine(warningLine, warningStyled));
        terminal.println("{}", boxLine(snapshotLine, snapshotLine));
        terminal.println("{}", boxLine("", ""));
        terminal.println("{}", boxLine(questionLine, questionLine));
        terminal.println("{}", boxLine("", ""));
        terminal.println("{}", boxLine(optionsPlain, optionsStyled));
        terminal.println("{}", boxLine("", ""));
        terminal.println("{}", boxLine(hintLine, hintLine));
        terminal.println("{}", "╰" + repeat("─", RecoveryBoxWidth + 2) + "╯");

        Terminal::waitForKey();

        switch (Terminal::readKey()) {
            case Key::Left:
            case Key::Right:
                adopt = !adopt;
                break;
            case Key::Enter:
                return adopt;
            case Key::Escape:
                return false;
            default:
                break;
        }
    }
}

std::expected<void, ContactError> ContactManager::addContact(const Contact& contact, const int insertAt) {
    if (contacts.size() >= Constants::ValidContactSize) {
        return std::unexpected(ContactError::CONTACT_FULL);
    }

    if (const auto result = contact.validate(); !result) {
        return std::unexpected(result.error());
    }

    if (uniqueNames.contains(contact.name)) {
        return std::unexpected(ContactError::NAME_REPEATED);
    }

    uniqueNames.insert(contact.name);
    if (insertAt > 0 && insertAt <= static_cast<int>(contacts.size())) {
        contacts.insert(contacts.begin() + insertAt - 1, contact);
    } else {
        contacts.push_back(contact);
    }
    if (!loading) {
        writeTempSnapshot();
    }
    return {};
}

std::expected<void, ContactError> ContactManager::deleteContact(const int id) {
    if (id <= 0 || id > static_cast<int>(contacts.size())) {
        return std::unexpected(ContactError::CONTACT_NOT_FOUND);
    }
    contacts.erase(contacts.begin() + id - 1);
    if (!loading) {
        writeTempSnapshot();
    }
    return {};
}

std::expected<void, ContactError> ContactManager::deleteContact(const std::string& name) {
    const auto it = std::ranges::find(contacts, name, &Contact::name);

    if (it == contacts.end()) {
        return std::unexpected(ContactError::CONTACT_NOT_FOUND);
    }
    uniqueNames.erase(it->name);
    contacts.erase(it);
    if (!loading) {
        writeTempSnapshot();
    }
    return {};
}

std::size_t ContactManager::contactCount() const noexcept {
    return contacts.size();
}

bool ContactManager::emptyContactList() const noexcept {
    return contacts.empty();
}

bool ContactManager::isContactListFull() const noexcept {
    return contacts.size() >= Constants::ValidContactSize;
}

std::expected<DisplayContact, ContactError> ContactManager::getContactVerbose(const int id) const {
    if (id <= 0 || id > static_cast<int>(contacts.size())) {
        return std::unexpected(ContactError::CONTACT_NOT_FOUND);
    }
    return DisplayContact{.id = id, .contact = contacts[id-1]};
}

std::vector<DisplayContact> ContactManager::getAllContactsStartingWith(const std::string& prefix) const {
    //  std::ranges::views chaining with std::views::enumerate is extremely complicated,
    //  so we use a simple loop for better readability.
    std::vector<DisplayContact> result;
    for (int i = 0; i < std::ssize(contacts); ++i) {
        if (contacts[i].name.starts_with(prefix)) {
            result.emplace_back(i + 1, contacts[i]);
        }
    }
    return result;
}

std::vector<DisplayContact> ContactManager::getAllContactsWithIDPrefixOf(const int idPrefix) const {
    std::vector<DisplayContact> result;
    const std::string prefixStr = std::to_string(idPrefix);

    for (int i = 0; i < std::ssize(contacts); ++i) {
        if (std::to_string(i + 1).rfind(prefixStr, 0) == 0) {
            result.emplace_back(i + 1, contacts[i]);
        }
    }

    return result;
}

std::vector<DisplayContact> ContactManager::getAllContactsPhoneStartsWith(const std::string& prefix) const {
    std::vector<DisplayContact> result;
    for (int i = 0; i < std::ssize(contacts); ++i) {
        if (contacts[i].phone.starts_with(prefix)) {
            result.emplace_back(i + 1, contacts[i]);
        }
    }
    return result;
}
