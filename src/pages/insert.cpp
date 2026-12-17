#include "insert.hpp"

#include "contact-manager.hpp"
#include "terminal.hpp"
#include "common/logger.hpp"

#include "utils/dialogs.hpp"
#include "utils/macros.hpp"

BEGIN_NAMESPACE()

GLOBAL_STRING Title = "Insert a contact.\nInstruction: Required Field; [Optional Field]\n";
GLOBAL_STRING FieldSelected = "    \033[32m{:<15} >\033[0m {}";
GLOBAL_STRING FieldUnselected = "    {:<15} · {}";

GLOBAL_STRING ConfirmBar = "\n  {}      {}";
GLOBAL_STRING SaveSelected = "\033[32m> Insert\033[0m";
GLOBAL_STRING SaveUnselected = "· Insert";
GLOBAL_STRING CancelSelected = "\033[31m> Cancel\033[0m";
GLOBAL_STRING CancelUnselected = "· Cancel";

GLOBAL_ARRAY Fields = {"ID", "Name", "Phone", "Group", "[Email]", "[Address]", "[Note]"};
GLOBAL_VAR FieldSize = std::ssize(Fields);
GLOBAL_ARRAY FieldAccessors = {&Contact::name, &Contact::phone, &Contact::group, &Contact::email, &Contact::address, &Contact::note};

GLOBAL_STRING MalformedRecordAlert = "Malformed record. Please ensure that there is no comma in any fields";
GLOBAL_STRING InvalidIDAlert = "Invalid ID. Please enter a positive integer.";
GLOBAL_STRING IDRepeatedAlert = "ID already exists. Please use a different ID.";
GLOBAL_STRING RepeatedNameAlert = "Name already exists. Please use a different name.";
GLOBAL_STRING EmptyNameAlert = "Name cannot be empty.";
GLOBAL_STRING EmptyGroupAlert = "Group cannot be empty.";
GLOBAL_STRING InvalidEmailAlert = "Invalid email address.";
GLOBAL_STRING InvalidPhoneNumberAlert = "Invalid phone number. Currently we only accept phone numbers from Mainland China.";

GLOBAL_STRING FullListAlert = "Sorry, but you have reached the maximum number of contacts.";

END_NAMESPACE

BEGIN_NAMESPACE(Pages)

void InsertPage::render(const ContactManager&, Terminal& terminal) {
    terminal.println(Title.data());

    for (const auto& [idx, field] : Fields | std::views::enumerate) {
        const bool selected = idx == pointerPos_;
        if (selected) selectedRow_ = terminal.row();
        std::string val;
        if (idx == 0) {
            val = std::format("{}(default){}", selected? Constants::ANSIEscapes::ColorBlue : "", Constants::ANSIEscapes::Reset);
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

    terminal.println(ConfirmBar,
        (pointerPos_ == 7 ? SaveSelected : SaveUnselected),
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
            //  Cancel insertion and go back to the list.
            draftContact_ = Contact{};
            Logger::instance().log(LogLevel::INFO, "Insert cancelled.");
            return NavRequest{Constants::Menu::List, "Insert cancelled.", Constants::ANSIEscapes::ColorYellow};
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
        //  Commit Insertion
        if (const auto result = contactManager.addContact(draftContact_)) {
            draftContact_ = {};
            Logger::instance().log(LogLevel::INFO, "Insert successful.");
            return NavRequest{Constants::Menu::List, "Insert successful.", Constants::ANSIEscapes::ColorGreen};
        }
        else {
            const auto [displayMessage, errorMessage] = getErrorMessage(result.error());
            message_ = std::format(
                DialogTemplate::CommonAlertTemplate,
                Constants::ANSIEscapes::ColorRed,
                displayMessage,
                Constants::ANSIEscapes::Reset
            );
            Logger::instance().log(LogLevel::ERROR,  "Insert failed. Reason: {}", errorMessage);
        }
    }
    else if (pointerPos_ == 8) {
        //  Cancel Insertion
        draftContact_ = Contact{};
        Logger::instance().log(LogLevel::INFO, "Insertion cancelled.");
        return NavRequest{Constants::Menu::List, "Insert cancelled.", Constants::ANSIEscapes::ColorYellow};
    }
    else {
        editField(terminal);
    }
    return std::nullopt;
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
    //  Cancelled (Esc / Ctrl+C): leave the field untouched.

    if (pointerPos_ < 6) {
        pointerPos_++;
    }
}

END_NAMESPACE
