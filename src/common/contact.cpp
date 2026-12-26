#include "contact.hpp"

#include "contact-manager.hpp"
#include "utils/functions.hpp"

std::expected<void, std::vector<ContactError>> Contact::validate() const {
    std::vector<ContactError> errors;

    if (trim(name).empty()) {
        errors.push_back(ContactError::NameEmpty);
    }

    if (trim(phone).empty()) {
        errors.push_back(ContactError::PhoneNumberEmpty);
    }
    else if (!isValidPhone(phone)) {
        errors.push_back(ContactError::PhoneNumberInvalid);
    }

    if (trim(group).empty()) {
        errors.push_back(ContactError::GroupEmpty);
    }

    if (name.contains(Delimiter) ||
        group.contains(Delimiter) ||
        email.contains(Delimiter) ||
        address.contains(Delimiter) ||
        note.contains(Delimiter) ||
        phone.contains(Delimiter)
    ) {
        errors.push_back(ContactError::RecordMalformed);
    }

    const auto trimmedEmail = trim(email);
    if (!trimmedEmail.empty() && !std::regex_match(trimmedEmail.data(), Constants::Regex::ValidEmail)) {
        errors.push_back(ContactError::EmailInvalid);
    }

    if (!errors.empty()) {
        return std::unexpected(errors);
    }

    return {};
}

std::expected<Contact, ContactError> Contact::fromRecord(const std::string& record) {
    const auto fields = splitRecord(record);

    if (fields.size() < Constants::FieldCount::Required || fields.size() > Constants::FieldCount::Maximum) {
        return std::unexpected(ContactError::RecordMalformed);
    }

    Contact contact{fields[0], fields[1], fields[2]};

    if (fields.size() > 3) contact.email = fields[3];
    if (fields.size() > 4) contact.address = fields[4];
    if (fields.size() > 5) contact.note = fields[5];

    if (const auto result = contact.validate(); !result) {
        return std::unexpected(result.error().front());
    }
    return contact;
}

std::string Contact::toRecord() const {
    return std::format("{:s},{:s},{:s},{:s},{:s},{:s}", name, phone, group, email, address, note);
}

std::ostream& operator<<(std::ostream& os, const Contact& contact) {
    return os << contact.toRecord();
}
