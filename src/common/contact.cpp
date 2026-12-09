#include "contact.hpp"

#include "contact-manager.hpp"
#include "utils/functions.hpp"

std::expected<void, ContactError> Contact::validate() const {
    if (name.empty()) {
        return std::unexpected(ContactError::EMPTY_NAME);
    }

    if (group.empty()) {
        return std::unexpected(ContactError::EMPTY_GROUP);
    }

    if (name.contains(Delimiter) ||
        group.contains(Delimiter) ||
        email.contains(Delimiter) ||
        address.contains(Delimiter) ||
        note.contains(Delimiter) ||
        phone.contains(Delimiter)
    ) {
        return std::unexpected(ContactError::MALFORMED_RECORD);
    }

    if (!phone.empty() && !isValidPhone(phone)) {
        return std::unexpected(ContactError::INVALID_PHONE_NUMBER);
    }

    if (!email.empty() && !std::regex_match(email, Constants::Regex::ValidEmail)) {
        return std::unexpected(ContactError::INVALID_EMAIL);
    }

    return {};
}

std::expected<Contact, ContactError> Contact::fromRecord(const std::string& record) {
    const auto fields = splitRecord(record);

    if (fields.size() < Constants::FieldCount::Required || fields.size() > Constants::FieldCount::Maximum) {
        return std::unexpected(ContactError::MALFORMED_RECORD);
    }

    Contact contact{fields[0], fields[1], fields[2]};

    if (fields.size() > 3) contact.email = fields[3];
    if (fields.size() > 4) contact.address = fields[4];
    if (fields.size() > 5) contact.note = fields[5];

    if (const auto result = contact.validate(); !result) {
        return std::unexpected(result.error());
    }
    return contact;
}

std::string Contact::toRecord() const {
    return std::format("{:s},{:s},{:s},{:s},{:s},{:s}", name, phone, group, email, address, note);
}

std::ostream& operator<<(std::ostream& os, const Contact& contact) {
    return os << contact.toRecord();
}
