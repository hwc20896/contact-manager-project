/**
 * @file contact-manager.hpp
 * @brief Contains the declaration of the ContactManager class.
 */
#pragma once

#include <expected>
#include <filesystem>
#include <functional>
#include <string>
#include <unordered_set>
#include <vector>

#include "common/contact.hpp"

namespace fs = std::filesystem;

class Terminal;

//  TODO: Upgrade this to std::expected<void, std::vector<ContactError>>
/**
 * @brief The result type of function that can fail with a ContactError.
 */
using ResultType = std::expected<void, ContactError>;

/**
 * @class ContactManager
 * @brief This class is responsible for managing the contacts.
 * @details This class is responsible for managing the contacts. Acts as a bridge between the database and the application.
 * @see Contact
 * @see ContactError
 */
class ContactManager final {
    public:
        /**
         * @brief Constructs a new Contact Manager object.
         * @param filePath The path to the database file.
         * @param terminal The terminal used to prompt about a leftover recovery snapshot.
         */
        explicit ContactManager(const fs::path& filePath, Terminal& terminal);
        ~ContactManager();

        ContactManager(const ContactManager&) = delete;
        ContactManager& operator=(const ContactManager&) = delete;

        ///  Move-constructs a ContactManager.
        ContactManager(ContactManager&&) noexcept = default;

        ///  Move-assigns a ContactManager.
        ///  @return A reference to this object.
        ContactManager& operator=(ContactManager&&) noexcept = default;

        /**
         * @brief Adds a contact to the database. Acts as POST method.
         * @code{.sql}
         * INSERT INTO contacts (name, phone, group, email, address, note) VALUES (?, ?, ?, ?, ?, ?);
         * @endcode
         * @param contact The contact to add.
         * @param insertAt The index at which to insert the contact. Defaults to -1, which means that the contact will be inserted at the end of the list.
         * @return a `std::expected<void, ContactError>`, where void means that the contact was added successfully.
         * @see ContactError
         */
        ResultType addContact(const Contact& contact, int insertAt = -1);

        /**
         * @brief Updates an existing contact, keeping its id. Acts as PUT method.
         * @code{.sql}
         * UPDATE contacts SET name = ?, phone = ?, ... WHERE id = ?;
         * @endcode
         * @param id The id of the contact to update.
         * @param contact The new value of the contact.
         * @return a `std::expected<void, ContactError>`, where void means that the contact was updated successfully.
         * @see ContactError
         */
        ResultType updateContact(int id, const Contact& contact);

        /**
         * @brief Deletes a contact, given its id, from the database. Acts as DELETE method.
         * @code{.sql}
         * DELETE FROM contacts WHERE id = ?;
         * @endcode
         * @param id The id of the contact to delete.
         * @return a `std::expected<void, ContactError>`, where void means that the contact was deleted successfully.
         * @see ContactError
         */
        ResultType deleteContact(int id);

        /**
         * @brief Deletes a contact, given its name, from the database. Acts as DELETE method.
         * @code{.sql}
         * DELETE FROM contacts WHERE name = ?;
         * @endcode
         * @param name The name of the contact to delete.
         * @return a `std::expected<void, ContactError>`, where void means that the contact was deleted successfully.
         * @see ContactError
         */
        ResultType deleteContact(const std::string& name);

        /**
         * @brief Gets all contacts from the database that start with the given prefix.
         * @code{.sql}
         * SELECT * FROM contacts WHERE name LIKE ?;
         * @endcode
         * @param prefix The prefix of the contact to get. If empty, get everything.
         * @return a list of contact.
         */
        std::vector<DisplayContact> getAllContactsStartingWith(const std::string& prefix = {}) const;

        /**
         * @brief Gets all contacts from the database that start with the given id prefix.\n
         * For example, if you call `getAllContactsWithIDPrefixOf(1)`, it will return all contacts that start with 1, such as 1, 12, 123, etc.
         * @param idPrefix The id prefix of the contact to get.
         * @return a list of contact.
         */
        std::vector<DisplayContact> getAllContactsWithIDPrefixOf(int idPrefix) const;

        /**
         * @brief Gets all contacts from the database that start with the given phone prefix.
         * @code{.sql}
         * SELECT * FROM contacts WHERE phone LIKE ?;
         * @endcode
         * @param prefix The phone prefix of the contact to get.
         * @return a list of contact.
         */
        std::vector<DisplayContact> getAllContactsPhoneStartsWith(const std::string& prefix) const;

        /**
         * @brief Gets a contact, given its id.
         * @code{.sql}
         * SELECT * FROM contacts WHERE id = ?;
         * @endcode
         * @param id The id of the contact to get.
         * @return a `std::expected<Contact, ContactError>`, where Contact means that the contact was found successfully.\n
         * @see ContactError
         */
        std::expected<DisplayContact, ContactError> getContactVerbose(int id) const;

        /**
         * @return the number of contacts in the list.
         */
        std::size_t contactCount() const noexcept;

        /**
         * @brief Checks if the contact list is empty.
         * @return true if the contact list is empty, false otherwise.
         */
        bool emptyContactList() const noexcept;

        /**
         * @brief Checks if the contact list is full.
         * @return true if the contact list is full, false otherwise.
         * @see Constants::ValidContactSize
         */
        bool isContactListFull() const noexcept;

    private:
        //   EVEN THE INTELLISENSE TELLS ME TO USE DATABASE API FOR THIS PROJECT.
        //   PERSONALLY, I'LL USE DUCKDB.
        std::vector<Contact> contacts;
        std::unordered_set<std::string> uniqueNames;
        std::unordered_set<int> uniqueIDs;

        fs::path filePath, tempPath;
        bool loading = false;

        bool writeTempSnapshot() const;
        bool promptRecovery(Terminal& terminal) const;
};
