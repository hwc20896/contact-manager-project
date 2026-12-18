/**
 *  @file contact.hpp
 *  @brief Contains the definition of the Contact and DisplayContact structs.
 */

#pragma once

#include <utility>
#include <string>
#include <expected>
#include <ostream>

/**
 * @enum ContactError
 * @brief Represents the errors that can occur when adding / deleting / fetching a contact.
 */
enum class ContactError : int {
    ID_REPEATED,  /**< The id of the contact is already present in the database. */
    NAME_REPEATED,  /**< The name of the contact is already present in the database. */
    EMPTY_NAME,  /**< The name of the contact is empty. */
    EMPTY_GROUP,  /**< The group of the contact is empty. */
    INVALID_EMAIL,  /**< The email of the contact is invalid. */
    INVALID_PHONE_NUMBER,  /**< The phone number of the contact is invalid. */
    MALFORMED_RECORD,  /**< The record is malformed. */

    CONTACT_NOT_FOUND,  /**< The contact was not found. */
    CONTACT_FULL,  /**< The contact list is full. */
};

/**
 *  @struct Contact
 *  @brief Represents a contact.
 *  @details The fields are declared as shown below:
 *  @code{sql}
 *  CREATE TABLE IF NOT EXISTS contacts (
 *      id INTEGER PRIMARY KEY,
 *      name TEXT UNIQUE NOT NULL,
 *      phone TEXT NOT NULL,
 *      group TEXT NOT NULL,
 *      email TEXT,
 *      address TEXT,
 *      note TEXT
 *  );
 *  @endcode
 */
struct Contact final {
    /// The name of the contact.
    std::string name;

    /// The phone number of the contact.
    std::string phone;

    /// The group of the contact.
    std::string group;

    /// The email of the contact.
    std::string email;

    /// The address of the contact.
    std::string address;

    /// The note of the contact.
    std::string note;

    Contact() = default;

    /**
     *  @brief Constructs a Contact object.
     *
     *  @param _name The name of the contact.
     *  @param _phone The phone number of the contact.
     *  @param _group The group of the contact.
     *  @param _email The email of the contact.
     *  @param _address The address of the contact.
     *  @param _note The note of the contact.
     */
    explicit Contact(
        std::string _name,
        std::string _phone,
        std::string _group,
        std::string _email = "",
        std::string _address = "",
        std::string _note = ""
    ) : name(std::move(_name)), phone(std::move(_phone)), group(std::move(_group)),
        email(std::move(_email)), address(std::move(_address)), note(std::move(_note)) {}

    /**
     *  @brief Creates a Contact object from a record.
     *
     *  @param record The record to create the contact from.
     *  @return The contact created from the record, or an error if the record is malformed.
     */
    static std::expected<Contact, ContactError> fromRecord(const std::string& record);

    /**
     *  @brief Inserts a contact into a stream.
     *
     *  @param os The stream to insert the contact into.
     *  @param contact The contact to insert into the stream.
     *  @return The stream with the contact inserted.
     */
    friend std::ostream& operator<<(std::ostream& os, const Contact& contact);

    /**
     *  @brief Converts a contact to a record.
     *  @return The record created from the contact.
     */
    [[nodiscard]]
    std::string toRecord() const;

    /**
     *  @brief Validates a contact.
     *  @return The result of the validation, where void indicates success.
     *  @see ContactError
     */
    std::expected<void, ContactError> validate() const;

    /**
     *  @brief Checks if two contacts are equal.
     *  @return True if the contacts are equal, false otherwise.
     */
    [[nodiscard]]
    constexpr bool operator==(const Contact&) const noexcept = default;

    /**
     *  @brief The delimiter used in the record.
     */
    static constexpr char Delimiter = ',';
};

/**
 *  @struct DisplayContact
 *  @brief Represents a contact to be displayed.
 *  @details The fields are declared as shown below:
 *  @code{.cpp}
 *  struct DisplayContact {
 *      int id = 0;
 *      Contact contact;
 *  };
 *  @endcode
 */
struct DisplayContact final {
    /// The id of the contact.
    int id = 0;

    /// The contact itself.
    Contact contact;
};
