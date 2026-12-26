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
#include "utils/dialogs.hpp"
#include "utils/functions.hpp"

namespace fs = std::filesystem;

namespace {
    bool isUsableSnapshot(const fs::path& snapshotPath) {
        std::error_code ec;
        const auto size = fs::file_size(snapshotPath, ec);
        if (ec || size == 0) {
            return false;
        }

        std::ifstream file(snapshotPath, std::ios::binary);
        if (!file) {
            return false;
        }

        bool hasRecord = false;
        std::string record;
        while (std::getline(file, record)) {
            if (record.empty()) continue;
            if (!Contact::fromRecord(record)) {
                return false;
            }
            hasRecord = true;
        }
        return !file.bad() && hasRecord;
    }
}

ContactManager::ContactManager(const fs::path& filePath, Terminal& terminal)
: filePath(filePath), tempPath(fs::path(filePath).concat(".tmp")) {
    fs::path sourcePath = filePath;
    if (fs::exists(tempPath)) {
        if (!isUsableSnapshot(tempPath)) {
            Logger::instance().log(LogLevel::Warn, "Ignoring empty or corrupted recovery snapshot '{}'.", tempPath.string());
            std::error_code ec;
            fs::remove(tempPath, ec);
            if (ec) {
                Logger::instance().log(LogLevel::Warn, "Failed to remove unusable snapshot '{}': {}", tempPath.string(), ec.message());
            }
        }
        else if (promptRecovery(terminal)) {
            Logger::instance().log(LogLevel::Warn, "Recovering contacts from '{}'.", tempPath.string());
            sourcePath = tempPath;
        }
        else {
            std::error_code ec;
            fs::remove(tempPath, ec);
            if (ec) {
                Logger::instance().log(LogLevel::Warn, "Failed to discard '{}': {}", tempPath.string(), ec.message());
            }
            else {
                Logger::instance().log(LogLevel::Warn, "Discarded recovery snapshot '{}'.", tempPath.string());
            }
        }
    }

    if (!fs::exists(sourcePath)) {
        Logger::instance().log(LogLevel::Warn, "'{}' does not exist. Creating a new one.", filePath.string());
        return;
    }

    loading = true;
    std::ifstream file(sourcePath, std::ios::binary);
    if (!file) {
        loading = false;
        canPersist = false;
        Logger::instance().log(LogLevel::Error,
            "Unable to open '{}'. Saving is disabled to protect the database.", sourcePath.string());
        return;
    }

    std::size_t nonEmptyRecords = 0;
    std::size_t loadedRecords = 0;
    std::string record;

    while (std::getline(file, record)) {
        if (record.empty()) continue;
        ++nonEmptyRecords;

        auto parsed = Contact::fromRecord(record);
        if (!parsed) {
            Logger::instance().log(LogLevel::Warn, "Skipping malformed record: '{}', error code: {}", record, std::to_underlying(parsed.error()));
            continue;
        }
        if (auto added = addContact(parsed.value()); !added) {
            Logger::instance().log(LogLevel::Error, "Invalid contact: {}", record);
            continue;
        }
        ++loadedRecords;
    }
    loading = false;

    if (file.bad()) {
        contacts.clear();
        uniqueNames.clear();
        canPersist = false;
        Logger::instance().log(LogLevel::Error,
            "Read error while loading '{}'. Saving is disabled.", sourcePath.string());
        return;
    }

    if (nonEmptyRecords > 0 && loadedRecords == 0) {
        canPersist = false;
        Logger::instance().log(LogLevel::Error,
            "'{}' contains no valid record. Saving is disabled to avoid overwriting it.", sourcePath.string());
    }
}

ContactManager::~ContactManager() {
    if (!canPersist) {
        Logger::instance().log(LogLevel::Warn, "Skipping save because the database could not be loaded safely.");
        return;
    }

    Logger::instance().log(LogLevel::Info, "Saving contacts to {}", filePath.string());

    //  Commit the final snapshot: the rename updates the CSV and removes the temp file.
    if (!writeTempSnapshot()) {
        Logger::instance().log(LogLevel::Error, "Save failed: unable to write the recovery snapshot.");
        return;
    }

    std::error_code ec;
    fs::rename(tempPath, filePath, ec);
    if (ec) {
        Logger::instance().log(LogLevel::Error, "Save failed: {}", ec.message());
    }
}

bool ContactManager::writeTempSnapshot() const {
    if (!canPersist) {
        return false;
    }

    const fs::path stagingPath = fs::path(tempPath).concat(".new");
    std::ofstream file(stagingPath, std::ios::trunc | std::ios::binary);
    if (!file) {
        Logger::instance().log(LogLevel::Error, "Unable to open '{}' for writing.", stagingPath.string());
        return false;
    }

    for (const auto& contact : contacts) {
        file << contact << '\n';
    }
    file.flush();
    file.close();

    if (!file) {
        Logger::instance().log(LogLevel::Error, "Failed while writing '{}'.", stagingPath.string());
        std::error_code ec;
        fs::remove(stagingPath, ec);
        return false;
    }

    std::error_code ec;
    fs::rename(stagingPath, tempPath, ec);
    if (ec) {
        Logger::instance().log(LogLevel::Error, "Failed to replace snapshot: {}", ec.message());
        std::error_code cleanup;
        fs::remove(stagingPath, cleanup);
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
        const auto optionsStyled = std::format("{}      {}",
            adopt? "<32>[</> Adopt <32>]</>" : "  Adopt  ",
            adopt? "  Discard  " : "<31>[</> Discard <31>]</>"
        );

        terminal.clearAll();
        terminal.println(DialogTemplate::boxTop());
        terminal.println(DialogTemplate::boxLine(warningLine, warningStyled));
        terminal.println(DialogTemplate::boxLine(snapshotLine, snapshotLine));
        terminal.println(DialogTemplate::boxLine("", ""));
        terminal.println(DialogTemplate::boxLine(questionLine, questionLine));
        terminal.println(DialogTemplate::boxLine("", ""));
        terminal.println(DialogTemplate::boxLine(optionsPlain, optionsStyled));
        terminal.println(DialogTemplate::boxLine("", ""));
        terminal.println(DialogTemplate::boxLine(hintLine, hintLine));
        terminal.println(DialogTemplate::boxBottom());

        switch (Terminal::waitForKey()) {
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

std::expected<void, std::vector<ContactError>> ContactManager::addContact(const Contact& contact, const int insertAt) {
    std::vector<ContactError> errors;

    if (contacts.size() >= Constants::ValidContactSize) {
        errors.push_back(ContactError::ContactFull);
    }

    if (const auto result = contact.validate(); !result) {
        const auto& validationErrors = result.error();
        errors.insert(errors.end(), validationErrors.begin(), validationErrors.end());
    }

    if (uniqueNames.contains(contact.name)) {
        errors.push_back(ContactError::NameRepeated);
    }

    if (!errors.empty()) {
        return std::unexpected(errors);
    }

    uniqueNames.insert(contact.name);
    const bool insertedAtPosition = insertAt > 0 && insertAt <= static_cast<int>(contacts.size());
    if (insertedAtPosition) {
        contacts.insert(contacts.begin() + insertAt - 1, contact);
    }
    else {
        contacts.push_back(contact);
    }

    if (!loading && !writeTempSnapshot()) {
        if (insertedAtPosition) {
            contacts.erase(contacts.begin() + insertAt - 1);
        }
        else {
            contacts.pop_back();
        }
        uniqueNames.erase(contact.name);
        return std::unexpected(std::vector<ContactError>{ContactError::PersistenceFailed});
    }

    return {};
}

std::expected<void, ContactError> ContactManager::deleteContact(const int id) {
    if (id <= 0 || id > static_cast<int>(contacts.size())) {
        return std::unexpected(ContactError::ContactNotFound);
    }

    const int index = id - 1;
    const Contact removed = contacts[index];
    contacts.erase(contacts.begin() + index);

    if (!loading && !writeTempSnapshot()) {
        contacts.insert(contacts.begin() + index, removed);
        return std::unexpected(ContactError::PersistenceFailed);
    }
    uniqueNames.erase(removed.name);
    return {};
}

std::expected<void, std::vector<ContactError>> ContactManager::updateContact(const int id, const Contact& contact) {
    std::vector<ContactError> errors;
    const bool validId = id > 0 && id <= static_cast<int>(contacts.size());

    if (!validId) {
        errors.push_back(ContactError::ContactNotFound);
    }

    if (const auto result = contact.validate(); !result) {
        const auto& validationErrors = result.error();
        errors.insert(errors.end(), validationErrors.begin(), validationErrors.end());
    }

    const bool nameChanged = validId && contact.name != contacts[id - 1].name;
    if (nameChanged && uniqueNames.contains(contact.name)) {
        errors.push_back(ContactError::NameRepeated);
    }

    if (!errors.empty()) {
        return std::unexpected(errors);
    }

    const Contact previous = contacts[id - 1];
    contacts[id - 1] = contact;

    if (!loading && !writeTempSnapshot()) {
        contacts[id - 1] = previous;
        return std::unexpected(std::vector<ContactError>{ContactError::PersistenceFailed});
    }

    if (nameChanged) {
        uniqueNames.erase(previous.name);
        uniqueNames.insert(contact.name);
    }
    return {};
}

std::expected<void, ContactError> ContactManager::deleteContact(const std::string& name) {
    const auto it = std::ranges::find(contacts, name, &Contact::name);

    if (it == contacts.end()) {
        return std::unexpected(ContactError::ContactNotFound);
    }

    const auto index = it - contacts.begin();
    const Contact removed = *it;
    contacts.erase(it);

    if (!loading && !writeTempSnapshot()) {
        contacts.insert(contacts.begin() + index, removed);
        return std::unexpected(ContactError::PersistenceFailed);
    }
    uniqueNames.erase(removed.name);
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
        return std::unexpected(ContactError::ContactNotFound);
    }
    return DisplayContact{.id = id, .contact = contacts[id-1]};
}

std::vector<DisplayContact> ContactManager::getAllContactsStartingWith(const std::string& prefix) const {
    //  std::ranges::views chaining with std::views::enumerate is extremely complicated,
    //  so we use a simple loop for better readability.
    std::vector<DisplayContact> result;
    for (int i = 0; i < std::ssize(contacts); i++) {
        if (contacts[i].name.starts_with(prefix)) {
            result.emplace_back(i + 1, contacts[i]);
        }
    }
    return result;
}

std::vector<DisplayContact> ContactManager::getAllContactsWithIDPrefixOf(const int idPrefix) const {
    std::vector<DisplayContact> result;
    const std::string prefixStr = std::to_string(idPrefix);

    for (int i = 0; i < std::ssize(contacts); i++) {
        if (std::to_string(i + 1).rfind(prefixStr, 0) == 0) {
            result.emplace_back(i + 1, contacts[i]);
        }
    }

    return result;
}

std::vector<DisplayContact> ContactManager::getAllContactsPhoneStartsWith(const std::string& prefix) const {
    std::vector<DisplayContact> result;
    for (int i = 0; i < std::ssize(contacts); i++) {
        if (contacts[i].phone.starts_with(prefix)) {
            result.emplace_back(i + 1, contacts[i]);
        }
    }
    return result;
}
