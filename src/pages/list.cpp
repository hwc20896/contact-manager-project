#include "list.hpp"

#include "contact-manager.hpp"
#include "terminal.hpp"

#include "utils/constants.hpp"
#include "utils/dialogs.hpp"
#include "utils/functions.hpp"
#include "utils/text.hpp"

#include <algorithm>
#include <charconv>

namespace {
    inline constexpr std::string_view TitleOfTitle = "{:<22}<1>WELCOME TO THE CONTACT MANAGER.</>\n";
    inline constexpr std::string_view Title = "{:<22}<1>Current Contact List</> ({:>2} items)\n";
    inline constexpr std::string_view Header = "│ {:<8} │ {:<30} │ {:<11} │ {:<20} │";
    inline constexpr std::string_view TopBar = "╭──────────┬────────────────────────────────┬─────────────┬──────────────────────╮";
    inline constexpr std::string_view HorizontalBar = "├──────────┼────────────────────────────────┼─────────────┼──────────────────────┤";
    inline constexpr std::string_view BottomBar = "╰──────────┴────────────────────────────────┴─────────────┴──────────────────────╯";
    inline constexpr std::string_view SelectedData = "│ (<32>{:04}</>) <32>></> │ <33>{}</> │ <33>{}</> │ <33>{}</> │";
    inline constexpr std::string_view UnselectedData = "│ ({:04}) · │ {} │ {} │ {} │";

    inline constexpr std::string_view PageModel = "{:<21}Page ({:<2} / {:>2})   {}   {}\n";
    inline constexpr std::string_view PageModelSelected = "{:<21}<32>Page ({:<2} / {:>2})</>   {} <32>-</> {}\n";
    inline constexpr std::string_view SearchBy = "Search (by <36>{:s}</>)";
    inline constexpr std::string_view SearchBySelected = "<32>Search </>(<32>by <36>{:s}</></>)";
    inline constexpr std::string_view SearchDisplayer = "{:<14}{:<17} : [ {} ]\n";
    inline constexpr std::string_view SearchDisplayerSelected = "{:<14}{:<17} : [ <32>{}</> ]\n";
    inline constexpr std::string_view OperationHints = "{:<14}[Enter] Select   [+] Insert New   [Esc] Quit";
    inline constexpr std::string_view OperationHintsSelected = "{:<14}[Enter] Edit Filter   [ < / > ] Switch Field   [Esc] Quit";

    inline constexpr std::string_view EmptyListHint = "No contacts yet. Press [+] to insert.";
    inline constexpr std::string_view NoMatchHint = "No contacts match the current filter.";
    inline constexpr std::string_view FullListAlert = "Sorry, but you have reached the maximum number of contacts.";

    inline constexpr int ListPageSize = 10;
    inline constexpr int TableBodyWidth = 78;

    namespace ColumnPadding {
        inline constexpr int Name = 30;
        inline constexpr int Phone = 11;
        inline constexpr int Group = 20;
    }
}

namespace Pages {
    void ListPage::render(const ContactManager& contactManager, Terminal& terminal) {
        const auto rows = filteredRows(contactManager);
        const int visible = static_cast<int>(rows.size());

        const int lastPage = visible == 0 ? 0 : (visible - 1) / ListPageSize;
        const int currentPage = std::clamp(currentPage_, 0, lastPage);
        const int first = currentPage * ListPageSize;
        const int last  = std::min(first + ListPageSize, visible);

        terminal.println(TitleOfTitle, "");
        terminal.println(Title, "", contactManager.contactCount());
        terminal.println(TopBar);
        terminal.println(Header, "ID", "Name", "Phone", "Group");
        terminal.println(HorizontalBar);

        if (visible == 0) {
            //  Keep the table frame intact and drop a hint inside the body.
            const std::string_view hint = filter_.empty() ? EmptyListHint : NoMatchHint;
            const int hintWidth = static_cast<int>(hint.size());
            const int leftPad = std::max(0, (TableBodyWidth - hintWidth) / 2);
            const int rightPad = std::max(0, TableBodyWidth - hintWidth - leftPad);
            terminal.println("| {}<90>{}</>{} |",
                std::string(leftPad, ' '),
                hint,
                std::string(rightPad, ' ')
            );
        }
        else {
            for (int i = first; i < last; i++) {
                const auto& [recordId, contact] = rows[i];
                const bool selected = i == pointerPos_;

                const std::string name  = Text::sanitizeForDisplay(Text::padRight(contact.name,  ColumnPadding::Name));
                const std::string phone = Text::sanitizeForDisplay(Text::padRight(contact.phone, ColumnPadding::Phone));
                const std::string group = Text::sanitizeForDisplay(Text::padRight(contact.group, ColumnPadding::Group));

                if (selected)
                    terminal.println(SelectedData, recordId, name, phone, group);
                else
                    terminal.println(UnselectedData, recordId, name, phone, group);
            }
        }

        terminal.println(BottomBar);
        terminal.println("");

        const int pageNumber = visible == 0 ? 0 : currentPage + 1;
        const int pageTotal  = visible == 0 ? 0 : lastPage + 1;

        const auto searchByText =
            searchBy_ == SearchField::Name  ? "Name"
          : searchBy_ == SearchField::Phone ? "Phone"
          :                                   "ID";

        const auto prevPageText = makeButton("[<]", pointerPos_ == visible, pageNumber > 1);
        const auto nextPageText = makeButton("[>]", pointerPos_ == visible, pageNumber < pageTotal);
        if (pointerPos_ == visible)
            terminal.println(PageModelSelected, "", pageNumber, pageTotal, prevPageText, nextPageText);
        else
            terminal.println(PageModel, "", pageNumber, pageTotal, prevPageText, nextPageText);

        searchRow_ = terminal.row();
        const std::string filterDisplay = Text::padRightStyled(Text::sanitizeForDisplay(filter_), 30);
        pointerPos_ == visible + 1 ? terminal.println(SearchDisplayerSelected, "",
            std::format(SearchBySelected, searchByText), filterDisplay
        ) : terminal.println(SearchDisplayer, "", std::format(SearchBy, searchByText), filterDisplay);

        pointerPos_ == visible + 1
            ? terminal.println(OperationHintsSelected, "")
            : terminal.println(OperationHints, "");

        if (!message_.empty()) {
            terminal.println("\n{}", message_);
        }
    }

    std::optional<NavRequest> ListPage::handleInput(const Key keyPress, ContactManager& contactManager, Terminal& terminal) {
        const auto rows = filteredRows(contactManager);
        const int visible = static_cast<int>(rows.size());
        const int lastPage = visible == 0 ? 0 : (visible - 1) / ListPageSize;
        const int currentPage = std::clamp(currentPage_, 0, lastPage);
        const int pageFirst = currentPage * ListPageSize;
        const int pageLast = std::min(pageFirst + ListPageSize, visible) - 1;

        switch (keyPress) {
            case Key::Plus: {
                if (contactManager.isContactListFull()) {
                    message_ = std::format(
                        DialogTemplate::CommonAlertTemplate,
                        FullListAlert
                    );
                    terminal.bell();
                    break;
                }
                return NavRequest(Constants::Menu::Insert);
            }
            case Key::Escape: {
                return NavRequest(std::nullopt);
            }
            default:
                break;
        }

        switch (keyPress) {
            case Key::Up: {
                if (pointerPos_ == 0 || pointerPos_ == pageFirst) {
                    terminal.bell();
                }
                else if (pointerPos_ == visible) {
                    pointerPos_ = pageLast;  //  page row -> bottom of the current page
                }
                else {
                    //  search row -> page row
                    //  or other situations
                    --pointerPos_;
                }
                break;
            }
            case Key::Down: {
                if (pointerPos_ == visible + 1) {
                    terminal.bell();
                }
                else if (pointerPos_ == visible) {
                    pointerPos_ = visible + 1;  //  page row -> search row
                }
                else if (pointerPos_ == pageLast) {
                    pointerPos_ = visible;  //  bottom of the current page -> page row
                }
                else {
                    pointerPos_++;
                }
                break;
            }
            case Key::Home: {
                currentPage_ = 0;
                pointerPos_ = 0;
                break;
            }
            case Key::End: {
                currentPage_ = lastPage;
                pointerPos_ = visible == 0 ? 0 : visible - 1;
                break;
            }
            case Key::Left:
            case Key::Right: {
                if (pointerPos_ == visible) {
                    const int target = std::clamp(currentPage + (keyPress == Key::Right ? 1 : -1), 0, lastPage);
                    if (target == currentPage) {
                        terminal.bell();
                        break;
                    }
                    currentPage_ = target;
                }
                else if (pointerPos_ == visible + 1) {
                    int target = std::to_underlying(searchBy_);
                    keyPress == Key::Left ? target-- : target++;
                    searchBy_ = static_cast<SearchField>(std::clamp(target, 0, 2));
                    //  The match set changes with the field, so keep the focus on the search row.
                    const int newVisible = static_cast<int>(filteredRows(contactManager).size());
                    const int newLastPage = newVisible == 0 ? 0 : (newVisible - 1) / ListPageSize;
                    currentPage_ = std::clamp(currentPage, 0, newLastPage);
                    pointerPos_ = newVisible + 1;
                }
                else {
                    terminal.bell();
                }
                break;
            }
            case Key::Enter: {
                if (pointerPos_ == visible + 1) {
                    editFilter(terminal);
                    break;
                }
                if (pointerPos_ == visible) {
                    terminal.bell();
                    break;
                }
                return NavRequest{Constants::Menu::Detail, "", "", rows[pointerPos_].id};
            }
            case Key::PageUp:
            case Key::PageDown: {
                const int target = std::clamp(currentPage + (keyPress == Key::PageDown ? 1 : -1), 0, lastPage);
                if (target == currentPage) {
                    terminal.bell();
                    break;
                }
                const int offset = std::clamp(pointerPos_ - pageFirst, 0, ListPageSize - 1);
                currentPage_ = target;
                if (pointerPos_ < visible) {
                    //  Keep the row offset inside the new page, clamped to its last row.
                    const int newFirst = target * ListPageSize;
                    const int newLast = std::min(newFirst + ListPageSize, visible) - 1;
                    pointerPos_ = std::min(newFirst + offset, newLast);
                }
                //  The page row and the search row keep the focus across page changes.
                break;
            }
            default:
                break;
        }
        return std::nullopt;
    }

    void ListPage::onEnter(std::string_view message, std::string_view color) {
        if (message.empty()) {
            message_.clear();
            return;
        }
        message_ = std::format("{}{}{}", color, message, Constants::ANSIEscapes::Reset);
    }

    void ListPage::editFilter(Terminal& terminal) {
        const std::string_view fieldName =
            searchBy_ == SearchField::Name  ? "Name"
          : searchBy_ == SearchField::Phone ? "Phone"
          :                                   "ID";

        if (const auto updated = terminal.readLine(searchRow_,
        std::format("          Search (by <36>{}</>)", fieldName), filter_)
        ) {
            filter_ = updated.value();
            //  The match set changed, reset the pointer to the first row.
            pointerPos_ = 0;
            currentPage_ = 0;
        }
        //  Canceled: keep the current filter and stay on the search row.
    }

    std::vector<DisplayContact> ListPage::filteredRows(const ContactManager& contactManager) const {
        if (filter_.empty()) {
            return contactManager.getAllContactsStartingWith();
        }
        switch (searchBy_) {
            case SearchField::Name: {
                return contactManager.getAllContactsStartingWith(filter_);
            }
            case SearchField::Phone: {
                return contactManager.getAllContactsPhoneStartsWith(filter_);
            }
            case SearchField::Index: {
                break;
            }
        }

        int prefix = 0;
        if (const auto [ptr, ec] = std::from_chars(filter_.data(), filter_.data() + filter_.size(), prefix);
            ec != std::errc{} || ptr != filter_.data() + filter_.size()
        ) {
            return {};
        }
        return contactManager.getAllContactsWithIDPrefixOf(prefix);
    }
}
