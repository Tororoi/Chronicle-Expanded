#include "expanded/core/menu_text.hpp"

#include <algorithm>
#include <cctype>
#include <map>
#include <utility>
#include <vector>

#include "clsmes.hpp"
#include "editloop.hpp"
#include "expanded/core/item_picture.hpp"
#include "itemdata.hpp"
#include "localize/localize.hpp"
#include "sysmes.hpp"
#include "text/gametext.hpp"

namespace expanded {

namespace {

constexpr int kDescriptionBase = 500;

enum class Bank {
    AllMenu,
    Shop,
};

// A bank as it was taken, with its message count to tell it from a later file at the same address.
struct Loaded {
    Bank bank;
    s16  count;
};

// Built on first use: providers register from other files' static initialisers.
struct Registry {
    std::map<const void *, Loaded>                           banks;
    std::map<int, WeaponTextProvider>                        weapons;
    std::map<int, std::vector<MenuTextProvider>>             messages;
    std::map<int, MenuTextProvider>                          system;
    std::map<int, MenuTextProvider>                          names;
    std::map<int, std::vector<TalkTextProvider>>             talk;
    std::map<int, std::vector<TalkTextProvider>>             event;
    std::vector<MessagePictureProvider>                      pictures;
    std::map<std::pair<const void *, int>, std::vector<s16>> built;
    // The providers the features registered as the program started, kept by the first reset.
    bool                                         kept = false;
    std::map<int, WeaponTextProvider>            own_weapons;
    std::map<int, std::vector<MenuTextProvider>> own_messages;
    std::map<int, MenuTextProvider>              own_system;
    std::map<int, MenuTextProvider>              own_names;
    std::map<int, std::vector<TalkTextProvider>> own_talk;
    std::map<int, std::vector<TalkTextProvider>> own_event;
    std::vector<MessagePictureProvider>          own_pictures;
};

Registry &Text() {
    static Registry registry;
    return registry;
}

bool SameName(std::string_view a, std::string_view b) {
    return std::ranges::equal(a, b, [](char x, char y) {
        return std::tolower(static_cast<unsigned char>(x)) == std::tolower(static_cast<unsigned char>(y));
    });
}

// The bank's own text of message id, as ClsMes::GetTextLineDataTop finds it.
const s16 *Find(const s16 *buff, int id) {
    const int  count = buff[0];
    const s16 *body = &buff[1];
    for (int i = 0; i < count; i++) {
        if (id == body[i * 2 + 1]) {
            return &body[count] + body[i * 2 + 2];
        }
    }
    return nullptr;
}

// The weapon whose description is message id, or 0.
int WeaponOf(int id) {
    for (int item = ITEM_WEAPON_START; item < ITEM_WEAPON_END; item++) {
        const COM_ITEM_INFO *info = GetCommonItemInfo(item);
        if (info != nullptr && info->msg + kDescriptionBase == id) {
            return item;
        }
    }
    return 0;
}

// The description lines of a weapon: its provider's, else the language files'.
std::optional<std::string> WeaponLines(int item_no) {
    if (auto provider = Text().weapons.find(item_no); provider != Text().weapons.end()) {
        if (std::optional<std::string> text = provider->second(item_no)) {
            return text;
        }
    }
    std::string text = LocalizeText(WeaponDescriptionKey(item_no), "");
    if (text.empty()) {
        return std::nullopt;
    }
    return text;
}

} // namespace

std::string WeaponDescriptionKey(int item_no) {
    return "expanded.weapon." + std::to_string(item_no) + ".description";
}

void SetWeaponDescription(int item_no, WeaponTextProvider provider) {
    if (provider != nullptr) {
        Text().weapons[item_no] = provider;
    } else {
        Text().weapons.erase(item_no);
    }
}

void SetMenuMessage(int message_id, MenuTextProvider provider) {
    if (provider == nullptr) {
        Text().messages.erase(message_id);
        return;
    }
    std::vector<MenuTextProvider> &providers = Text().messages[message_id];
    if (std::ranges::find(providers, provider) == providers.end()) {
        providers.push_back(provider);
    }
}

void SetSystemMessage(int message_id, MenuTextProvider provider) {
    if (provider != nullptr) {
        Text().system[message_id] = provider;
    } else {
        Text().system.erase(message_id);
    }
}

void SetInsertedName(int message_id, MenuTextProvider provider) {
    if (provider != nullptr) {
        Text().names[message_id] = provider;
    } else {
        Text().names.erase(message_id);
    }
}

namespace {

void AddTextProvider(std::map<int, std::vector<TalkTextProvider>> &bank, int message_id, TalkTextProvider provider) {
    if (provider == nullptr) {
        bank.erase(message_id);
        return;
    }
    std::vector<TalkTextProvider> &providers = bank[message_id];
    if (std::ranges::find(providers, provider) == providers.end()) {
        providers.push_back(provider);
    }
}

// A town window's message from its bank's own text through providers, each working on the text as the ones before it
// left it; null for the bank's own.
short *ProvidedText(const short *buff, int id, const std::vector<TalkTextProvider> &providers) {
    const s16 *own = Find(buff, id);
    if (own == nullptr) {
        return nullptr;
    }
    std::optional<std::string> text;
    for (TalkTextProvider provider : providers) {
        if (std::optional<std::string> made = provider(text ? *text : GameTextDecode(own))) {
            text = std::move(made);
        }
    }
    if (!text) {
        return nullptr;
    }
    std::vector<s16> &kept = Text().built[{buff, id}];
    kept.clear();
    GameTextEncode(*text, kept);
    return kept.data();
}

} // namespace

void SetTalkMessage(int message_id, TalkTextProvider provider) {
    AddTextProvider(Text().talk, message_id, provider);
}

void SetEventMessage(int message_id, TalkTextProvider provider) {
    AddTextProvider(Text().event, message_id, provider);
}

void AddMessagePicture(MessagePictureProvider provider) {
    std::vector<MessagePictureProvider> &providers = Text().pictures;
    if (std::ranges::find(providers, provider) == providers.end()) {
        providers.push_back(provider);
    }
}

bool MessagePicture(const ClsMes &mes, int code, const CRect_i_ &screen, int alpha) {
    for (MessagePictureProvider provider : Text().pictures) {
        if (const int item_no = provider(mes, code); item_no != 0) {
            return DrawItemPicture(item_no, screen, alpha);
        }
    }
    return false;
}

void MenuTextLoaded(std::string_view name, const void *data) {
    if (data == nullptr) {
        return;
    }
    const s16 count = static_cast<const s16 *>(data)[0];
    if (SameName(name, "allmenu.mes")) {
        Text().banks[data] = {Bank::AllMenu, count};
    } else if (SameName(name, "itemshop.bin")) {
        Text().banks[data] = {Bank::Shop, count};
    } else {
        Text().banks.erase(data);
    }
}

short *MenuText(const short *buff, int id) {
    if (auto message = Text().system.find(id); buff != nullptr && buff == SystemMessageWindow().buff && message != Text().system.end()) {
        std::optional<std::string> text = message->second();
        if (!text) {
            return nullptr;
        }
        std::vector<s16> &kept = Text().built[{buff, id}];
        kept.clear();
        GameTextEncode(*text, kept);
        return kept.data();
    }
    if (auto message = Text().talk.find(id); buff != nullptr && buff == EditMes1.buff && message != Text().talk.end()) {
        return ProvidedText(buff, id, message->second);
    }
    if (auto message = Text().event.find(id); buff != nullptr && buff == EditEventMes1.buff && message != Text().event.end()) {
        return ProvidedText(buff, id, message->second);
    }
    auto bank = buff != nullptr ? Text().banks.find(buff) : Text().banks.end();
    if (bank == Text().banks.end() || bank->second.count != buff[0]) {
        return nullptr;
    }
    std::vector<s16> codes;
    if (auto message = Text().messages.find(id); bank->second.bank == Bank::AllMenu && message != Text().messages.end()) {
        for (MenuTextProvider provider : message->second) {
            if (std::optional<std::string> text = provider()) {
                GameTextEncode(*text, codes);
                break;
            }
        }
    }
    if (codes.empty() && id > kDescriptionBase) {
        const int                  item = WeaponOf(id);
        const s16                 *retail = item != 0 ? Find(buff, id) : nullptr;
        std::optional<std::string> lines = retail != nullptr ? WeaponLines(item) : std::nullopt;
        if (lines) {
            // The disc's name line, then the Expanded lines.
            for (const s16 *at = retail; *at != MES_CODE_END && *at != MES_CODE_NEWLINE; at++) {
                codes.push_back(*at);
            }
            codes.push_back(MES_CODE_NEWLINE);
            GameTextEncode(*lines, codes);
        }
    }
    if (codes.empty()) {
        return nullptr;
    }
    std::vector<s16> &kept = Text().built[{buff, id}];
    kept = std::move(codes);
    return kept.data();
}

short *InsertedName(int id) {
    auto name = Text().names.find(id);
    if (name == Text().names.end()) {
        return nullptr;
    }
    std::optional<std::string> text = name->second();
    if (!text) {
        return nullptr;
    }
    std::vector<s16> &kept = Text().built[{nullptr, id}];
    kept.clear();
    GameTextEncode(*text, kept);
    return kept.data();
}

void MenuTextReset() {
    Registry &text = Text();
    if (!text.kept) {
        text.kept = true;
        text.own_weapons = text.weapons;
        text.own_messages = text.messages;
        text.own_system = text.system;
        text.own_names = text.names;
        text.own_talk = text.talk;
        text.own_event = text.event;
        text.own_pictures = text.pictures;
    }
    text.banks.clear();
    text.built.clear();
    text.weapons = text.own_weapons;
    text.messages = text.own_messages;
    text.system = text.own_system;
    text.names = text.own_names;
    text.talk = text.own_talk;
    text.event = text.own_event;
    text.pictures = text.own_pictures;
}

} // namespace expanded
