#include "contact-manager.hpp"

#include <cmath>
#include <fstream>
#include <filesystem>
#include <print>
#include <algorithm>
#include <ranges>
#include <stacktrace>

#include "terminal.hpp"
#include "utils/constants.hpp"
#include "utils/functions.hpp"

namespace fs = std::filesystem;

ContactManager::ContactManager(const fs::path& filePath)
: filePath(filePath), tempPath(fs::path(filePath).concat(".tmp")) {
    //  CREATE TABLE IF NOT EXISTS contacts AS SELECT * FROM 'contacts.csv';
    if (!fs::exists(filePath)) {
        //  warning("'${filePath}' does not exist. Creating a new one.");
        Terminal::warning(std::format("[WARNING] '{}' does not exist. Creating a new one.", filePath.string()));
        return;
    }

    std::ifstream file(filePath);
    std::string record;

    while (std::getline(file, record)) {
        if (record.empty()) continue;

        auto parsed = Contact::fromRecord(record);
        if (!parsed) {
            Terminal::warning(std::format("[WARNING] Skipping malformed record: {}", record));
            continue;
        }
        if (auto added = addContact(parsed.value()); !added) {
            Terminal::error(std::format("[ERROR] Invalid contact: {}", record));
        }
    }
}

ContactManager::~ContactManager() {
    Terminal::info(std::format("Saving contacts to {}", filePath.string()));

    const fs::path temp = fs::path(filePath).concat(".tmp");

    {
        std::ofstream file(temp);
        if (!file) return;
        for (const auto& contact : contacts) {
            file << contact << '\n';
        }
        if (!file) return;
    }

    std::error_code ec;
    fs::rename(temp, filePath, ec);
    if (ec) {
        Terminal::error(std::format("[ERROR] Save failed: {}", ec.message()));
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
    return {};
}

std::expected<void, ContactError> ContactManager::deleteContact(const int id) {
    if (id <= 0 || id > static_cast<int>(contacts.size())) {
        return std::unexpected(ContactError::CONTACT_NOT_FOUND);
    }
    contacts.erase(contacts.begin() + id - 1);
    return {};
}

std::expected<void, ContactError> ContactManager::deleteContact(const std::string& name) {
    const auto it = std::ranges::find(contacts, name, &Contact::name);

    if (it == contacts.end()) {
        return std::unexpected(ContactError::CONTACT_NOT_FOUND);
    }
    uniqueNames.erase(it->name);
    contacts.erase(it);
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
    std::vector<DisplayContact> result;
    for (int i = 0; i < std::ssize(contacts); ++i) {
        if (contacts[i].name.starts_with(prefix)) {
            result.emplace_back(i + 1, contacts[i]);
        }
    }
    return result;
}

std::vector<DisplayContact> ContactManager::getAllContactsWithIDPrefixOf(int idPrefix) const {
    std::vector<DisplayContact> result;
    const std::string prefixStr = std::to_string(idPrefix);

    for (int i = 0; i < std::ssize(contacts); ++i) {
        if (std::to_string(i).rfind(prefixStr, 0) == 0) {
            result.emplace_back(i + 1, contacts[i]);
        }
    }

    return result;
}
