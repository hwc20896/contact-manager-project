/**
 *  @file contact.hpp
 *  @brief Contains the definition of the Contact and DisplayContact structs.
 */

#pragma once

#include <utility>
#include <string>
#include <expected>
#include <ostream>
#include <vector>
#include <array>

/**
 * @enum ContactError
 * @brief Represents the errors that can occur when adding / deleting / fetching a contact.
 */
enum class ContactError : int {
    IDRepeated,  /**< The id of the contact is already present in the database. */
    NameRepeated,  /**< The name of the contact is already present in the database. */
    NameEmpty,  /**< The name of the contact is empty. */
    PhoneNumberEmpty,  /**< The phone number of the contact is empty. */
    GroupEmpty,  /**< The group of the contact is empty. */
    EmailInvalid,  /**< The email of the contact is invalid. */
    PhoneNumberInvalid,  /**< The phone number of the contact is invalid. */
    RecordMalformed,  /**< The record is malformed. */

    ContactNotFound,  /**< The contact was not found. */
    ContactFull,  /**< The contact list is full. */
    PersistenceFailed,  /**< The change could not be written to the recovery snapshot. */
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
    constexpr explicit Contact(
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
     *  @return The result of the validation, where void indicates success and a vector of
     *  all detected errors otherwise.
     *  @see ContactError
     */
    std::expected<void, std::vector<ContactError>> validate() const;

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

    /**
     *  @brief Gets a field from the contact.
     *  @param idx The index of the field to get.
     *  @return The field value.
     *  @throw std::out_of_range if the index is out of range, i.e., idx >= 6.
     */
    constexpr const std::string& operator[](std::size_t idx) const;

    /**
     *  @brief Gets a field from the contact.
     *  @param idx The index of the field to get.
     *  @return The field value.
     *  @throw std::out_of_range if the index is out of range, i.e., idx >= 6.
     */
    constexpr std::string& operator[](std::size_t idx);

    private:
        static constexpr std::array FieldAccessors = {
            &Contact::name,
            &Contact::phone,
            &Contact::group,
            &Contact::email,
            &Contact::address,
            &Contact::note
        };

        static constexpr std::size_t FieldCount = FieldAccessors.size();
};

constexpr std::string& Contact::operator[](const std::size_t idx) {
    if (idx >= FieldCount) throw std::out_of_range("Contact out of range");
    return this->*FieldAccessors.at(idx);
}

constexpr const std::string& Contact::operator[](const std::size_t idx) const {
    if (idx >= FieldCount) throw std::out_of_range("Contact out of range");
    return this->*FieldAccessors.at(idx);
}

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
