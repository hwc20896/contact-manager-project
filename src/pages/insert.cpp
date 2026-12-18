#include "insert.hpp"

#include <cstdint>

#include "contact-manager.hpp"
#include "terminal.hpp"
#include "common/logger.hpp"

#include "utils/dialogs.hpp"

namespace {
    inline constexpr std::string_view InsertTitle = "  Insert a contact.\n  Required fields are marked with \033[1;31m*\033[0m. [Brackets] indicate optional fields.\n";
    inline constexpr std::string_view EditTitle = "  Edit a contact.\n  Required fields are marked with \033[1;31m*\033[0m. [Brackets] indicate optional fields.\n";
    inline constexpr std::string_view FieldSelected = "│   \033[32m{:<15} >\033[0m {}";
    inline constexpr std::string_view FieldUnselected = "│   {:<15} · {}";

    inline constexpr std::string_view ConfirmBar = "\n  {}      {}";
    inline constexpr std::string_view InsertSelected = "\033[32m> Insert\033[0m";
    inline constexpr std::string_view InsertUnselected = "· Insert";
    inline constexpr std::string_view SaveSelected = "\033[32m> Save\033[0m";
    inline constexpr std::string_view SaveUnselected = "· Save";
    inline constexpr std::string_view CancelSelected = "\033[31m> Cancel\033[0m";
    inline constexpr std::string_view CancelUnselected = "· Cancel";

    inline constexpr std::array<const char*, 7> Fields = {"ID", "Name *", "Phone *", "Group *", "[Email]", "[Address]", "[Note]"};
    inline constexpr int64_t FieldSize = std::ssize(Fields);
    inline constexpr std::array FieldAccessors = {&Contact::name, &Contact::phone, &Contact::group, &Contact::email, &Contact::address, &Contact::note};

    inline constexpr std::string_view MalformedRecordAlert = "Malformed record. Please ensure that there is no comma in any fields";
    inline constexpr std::string_view IDRepeatedAlert = "ID already exists. Please use a different ID.";
    inline constexpr std::string_view RepeatedNameAlert = "Name already exists. Please use a different name.";
    inline constexpr std::string_view EmptyNameAlert = "Name cannot be empty.";
    inline constexpr std::string_view EmptyGroupAlert = "Group cannot be empty.";
    inline constexpr std::string_view InvalidEmailAlert = "Invalid email address.";
    inline constexpr std::string_view InvalidPhoneNumberAlert = "Invalid phone number. Currently we only accept phone numbers from Mainland China.";

    inline constexpr std::string_view FullListAlert = "Sorry, but you have reached the maximum number of contacts.";
}

namespace Pages {
    void InsertPage::beginEdit(const int id, const Contact& contact) {
        editingId_ = id;
        draftContact_ = contact;
        pointerPos_ = 1;  //  Start on the first editable field.
    }

    void InsertPage::render(const ContactManager&, Terminal& terminal) {
        const bool editing = editingId_ != 0;
        terminal.println("{}", editing ? EditTitle : InsertTitle);

        std::println("╭──────────────────────────────────────────────────");
        std::println("│   Field             Value");
        std::println("├──────────────────────────────────────────────────");
        for (const auto& [idx, field] : Fields | std::views::enumerate) {
            const bool selected = idx == pointerPos_;
            if (selected) selectedRow_ = terminal.row();
            std::string val;
            if (idx == 0) {
                if (editing) {
                    val = std::format("{}{:04}{}", Constants::ANSIEscapes::ColorBlue, editingId_, Constants::ANSIEscapes::Reset);
                }
                else {
                    val = std::format("{}(auto-generated){}", selected? Constants::ANSIEscapes::ColorBlue : "", Constants::ANSIEscapes::Reset);
                }
            }
            else {
                //  Might be better to call std::invoke(FieldAccessors[idx-1], currentContact) instead
                const auto& text = draftContact_.*FieldAccessors[idx-1];
                val = std::format(
                    DialogTemplate::CommonAlertTemplate,
                    text.empty() ? Constants::ANSIEscapes::ColorLightGray : selected ? Constants::ANSIEscapes::ColorYellow : Constants::ANSIEscapes::Reset,
                    text.empty() ? "<empty>" : text,
                    Constants::ANSIEscapes::Reset
                );
            }
            if (selected) {
                terminal.println(FieldSelected, Fields[idx], val);
            }
            else {
                terminal.println(FieldUnselected, Fields[idx], val);
            }
        }
        std::println("╰──────────────────────────────────────────────────");

        terminal.println(ConfirmBar,
            pointerPos_ == 7
                ? (editing ? SaveSelected : InsertSelected)
                : (editing ? SaveUnselected : InsertUnselected),
            (pointerPos_ == 8 ? CancelSelected : CancelUnselected)
        );

        if (!message_.empty()) {
            terminal.println("\n{}\n", message_);
        }
    }

    void InsertPage::onEnter(std::string_view message, std::string_view color) {
        if (message.empty()) {
            message_.clear();
            return;
        }
        message_ = std::format(
            DialogTemplate::CommonAlertTemplate,
            color,
            message,
            Constants::ANSIEscapes::Reset
        );
    }

    std::optional<NavRequest> InsertPage::handleInput(const Key& key, ContactManager& contactManager, Terminal& terminal) {
        switch (key) {
        case Key::Up: {
            if (pointerPos_ == 7 || pointerPos_ == 8) {
                pointerPos_ = 6;
            }
            else {
                pointerPos_--;
                if (pointerPos_ < 0) {
                    pointerPos_ = FieldSize - 1;
                }
            }
            break;
        }
        case Key::Down: {
            if (pointerPos_ == 7 || pointerPos_ == 8) {
                terminal.bell();
            }
            else {
                pointerPos_++;
            }
            break;
        }
        case Key::Left:
        case Key::Right: {
            if (pointerPos_ == 7) {
                pointerPos_ = 8;
            }
            else if (pointerPos_ == 8) {
                pointerPos_ = 7;
            }
            else {
                terminal.bell();
            }
            break;
        }
        case Key::Enter: {
            return handleSelection(contactManager, terminal);
        }
        case Key::Escape: {
            return cancel();
        }
        default:
            break;
        }
        return std::nullopt;
    }

    std::optional<NavRequest> InsertPage::handleSelection(ContactManager& contactManager, Terminal& terminal) {
        if (pointerPos_ == 0) {
            terminal.bell();
        }
        else if (pointerPos_ == 7) {
            //  Commit insertion or edit.
            const ResultType result = editingId_ != 0
                ? contactManager.updateContact(editingId_, draftContact_)
                : contactManager.addContact(draftContact_);

            if (result) {
                const int editedId = editingId_;
                draftContact_ = Contact{};
                editingId_ = 0;
                if (editedId != 0) {
                    Logger::instance().log(LogLevel::INFO, "Edit successful.");
                    return NavRequest{Constants::Menu::Detail, "Contact updated.", Constants::ANSIEscapes::ColorGreen, editedId};
                }
                Logger::instance().log(LogLevel::INFO, "Insert successful.");
                return NavRequest{Constants::Menu::List, "Insert successful.", Constants::ANSIEscapes::ColorGreen};
            }

            const auto [displayMessage, errorMessage] = getErrorMessage(result.error());
            message_ = std::format(
                DialogTemplate::CommonAlertTemplate,
                Constants::ANSIEscapes::ColorRed,
                displayMessage,
                Constants::ANSIEscapes::Reset
            );
            Logger::instance().log(LogLevel::ERROR, "{} failed. Reason: {}", editingId_ != 0 ? "Edit" : "Insert", errorMessage);
        }
        else if (pointerPos_ == 8) {
            return cancel();
        }
        else {
            editField(terminal);
        }
        return std::nullopt;
    }

    NavRequest InsertPage::cancel() {
        draftContact_ = Contact{};
        const int editedId = editingId_;
        editingId_ = 0;
        if (editedId != 0) {
            Logger::instance().log(LogLevel::INFO, "Edit cancelled.");
            return NavRequest{Constants::Menu::Detail, "Edit cancelled.", Constants::ANSIEscapes::ColorYellow, editedId};
        }
        Logger::instance().log(LogLevel::INFO, "Insertion cancelled.");
        return NavRequest{Constants::Menu::List, "Insert cancelled.", Constants::ANSIEscapes::ColorYellow};
    }

    std::tuple<std::string_view, std::string_view> InsertPage::getErrorMessage(const ContactError error) {
        switch (error) {
            case ContactError::ID_REPEATED: return {IDRepeatedAlert, "ID repeated"};
            case ContactError::EMPTY_NAME: return {EmptyNameAlert, "Empty name"};
            case ContactError::NAME_REPEATED: return {RepeatedNameAlert, "Name repeated"};
            case ContactError::EMPTY_GROUP: return {EmptyGroupAlert, "Empty group"};
            case ContactError::INVALID_EMAIL: return {InvalidEmailAlert, "Invalid email"};
            case ContactError::INVALID_PHONE_NUMBER: return {InvalidPhoneNumberAlert, "Invalid phone number"};
            case ContactError::CONTACT_FULL: return {FullListAlert, "Contact list full"};
            case ContactError::MALFORMED_RECORD: return {MalformedRecordAlert, "Malformed record"};
            default: return {"Unknown error", "Unknown error"};
        }
    }

    void InsertPage::editField(Terminal& terminal) {
        std::string& field = draftContact_.*FieldAccessors[pointerPos_-1];

        if (const auto updated = terminal.readLine(selectedRow_, Fields[pointerPos_], field)) {
            if (!updated->empty()) {
                field = *updated;
            }
            else if (pointerPos_ == 4 || pointerPos_ == 5 || pointerPos_ == 6) {
                field = "";
            }
        }
        //  Canceled (Esc / Ctrl+C): leave the field untouched.

        if (pointerPos_ < 6) {
            pointerPos_++;
        }
    }
}
