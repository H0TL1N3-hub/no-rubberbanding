// Every text of the page, in the thirteen languages of the game. To add one: a code, a row of texts and its locales in localeLanguage().
#pragma once
#include "core.h"
namespace lang {
enum Text { NAME, CAP, CAP_HELP, EXTRA, EXTRA_HELP, WAIT, WAIT_HELP, LANGUAGE, LANGUAGE_HELP, YES, NO, AUTO, DEFAULT, BACK, RESTORE, BUSY, TEXTS };
enum Language { EN, PT, ES, ES_419, FR, IT, DE, PL, RU, JA, KO, ZH, ZH_TW, COUNT };
const char* const kCodes[COUNT] = {"en", "pt", "es", "es-419", "fr", "it", "de", "pl", "ru", "ja", "ko", "zh", "zh-tw"};
const wchar_t* const kText[COUNT][TEXTS] = {
    {L"English", L"Speed limit for rivals", L"Holds each rival at the top speed of its own car, so nobody flies past you with speed the car does not have. Your car is never touched.",
     L"Rivals' extra power (%)", L"Engine power and grip the game gives rivals on top of what their cars have, including to catch up with you. 0 = none, 100 = like the original game.",
     L"Wait for you (%)", L"How much the game slows down rivals who are far ahead of you. 0 = nobody waits, 100 = like the original game.",
     L"Language", L"Language of this page. Auto follows the language of the game.", L"Yes", L"No", L"Auto", L"Default: ", L"BACK", L"RESTORE DEFAULT", L"Another mod is already controlling this, so changes here have no effect."},
    {L"Português (Brasil)", L"Limite de velocidade dos rivais", L"Segura cada rival na velocidade máxima do próprio carro, para ninguém passar por você com uma velocidade que o carro não tem. O seu carro nunca é alterado.",
     L"Força extra dos rivais (%)", L"Motor e aderência a mais que o jogo dá aos rivais, inclusive para te alcançar. 0 = nenhuma, 100 = como o jogo original.",
     L"Esperar por você (%)", L"Quanto o jogo freia quem está muito à sua frente. 0 = ninguém espera, 100 = como o jogo original.",
     L"Idioma", L"Idioma desta página. Automático segue o idioma do jogo.", L"Sim", L"Não", L"Automático", L"Padrão: ", L"VOLTAR", L"RESTAURAR PADRÃO", L"Outro mod já está controlando isto, então mudar aqui não tem efeito."},
    {L"Español (España)", L"Límite de velocidad de los rivales", L"Mantiene a cada rival en la velocidad máxima de su propio coche, así nadie te adelanta con una velocidad que el coche no tiene. Tu coche nunca se toca.",
     L"Potencia extra de los rivales (%)", L"Motor y agarre que el juego da a los rivales por encima de lo que tienen sus coches, también para alcanzarte. 0 = nada, 100 = como el juego original.",
     L"Esperarte (%)", L"Cuánto frena el juego a los rivales que van muy por delante de ti. 0 = nadie espera, 100 = como el juego original.",
     L"Idioma", L"Idioma de esta página. Automático sigue el idioma del juego.", L"Sí", L"No", L"Automático", L"Predeterminado: ", L"VOLVER", L"RESTAURAR VALOR", L"Otro mod ya controla esto, así que los cambios aquí no tienen efecto."},
    {L"Español (Latinoamérica)", L"Límite de velocidad de los rivales", L"Mantiene a cada rival en la velocidad máxima de su propio auto, así nadie te adelanta con una velocidad que el auto no tiene. Tu auto nunca se toca.",
     L"Potencia extra de los rivales (%)", L"Motor y agarre que el juego da a los rivales por encima de lo que tienen sus autos, también para alcanzarte. 0 = nada, 100 = como el juego original.",
     L"Esperarte (%)", L"Cuánto frena el juego a los rivales que van muy por delante de ti. 0 = nadie espera, 100 = como el juego original.",
     L"Idioma", L"Idioma de esta página. Automático sigue el idioma del juego.", L"Sí", L"No", L"Automático", L"Predeterminado: ", L"VOLVER", L"RESTAURAR VALOR", L"Otro mod ya controla esto, así que los cambios aquí no tienen efecto."},
    {L"Français", L"Limite de vitesse des rivaux", L"Maintient chaque rival à la vitesse maximale de sa propre voiture : personne ne vous double avec une vitesse que sa voiture n’a pas. Votre voiture n’est jamais modifiée.",
     L"Puissance en plus des rivaux (%)", L"Puissance et adhérence que le jeu donne aux rivaux en plus de ce que leurs voitures ont, y compris pour vous rattraper. 0 = aucune, 100 = comme le jeu d’origine.",
     L"Vous attendre (%)", L"À quel point le jeu ralentit les rivaux loin devant vous. 0 = personne n’attend, 100 = comme le jeu d’origine.",
     L"Langue", L"Langue de cette page. Auto suit la langue du jeu.", L"Oui", L"Non", L"Auto", L"Par défaut : ", L"RETOUR", L"VALEUR PAR DÉFAUT", L"Un autre mod contrôle déjà ce réglage : le modifier ici n’a aucun effet."},
    {L"Italiano", L"Limite di velocità dei rivali", L"Mantiene ogni rivale alla velocità massima della propria auto, così nessuno ti supera con una velocità che la sua auto non ha. La tua auto non viene mai modificata.",
     L"Potenza extra dei rivali (%)", L"Potenza e aderenza che il gioco dà ai rivali oltre a quelle delle loro auto, anche per raggiungerti. 0 = nessuna, 100 = come nel gioco originale.",
     L"Aspettarti (%)", L"Quanto il gioco rallenta i rivali molto più avanti di te. 0 = nessuno aspetta, 100 = come nel gioco originale.",
     L"Lingua", L"Lingua di questa pagina. Automatico segue la lingua del gioco.", L"Sì", L"No", L"Automatico", L"Predefinito: ", L"INDIETRO", L"RIPRISTINA", L"Un altro mod controlla già questa opzione, quindi le modifiche qui non hanno effetto."},
    {L"Deutsch", L"Tempolimit für Gegner", L"Begrenzt jeden Gegner auf die Höchstgeschwindigkeit seines eigenen Autos, damit dich niemand mit einem Tempo überholt, das sein Auto gar nicht erreicht. Dein Auto bleibt immer unverändert.",
     L"Zusatzleistung der Gegner (%)", L"Motorleistung und Grip, die das Spiel den Gegnern zusätzlich zu ihren Autos gibt, auch um dich einzuholen. 0 = keine, 100 = wie im Originalspiel.",
     L"Auf dich warten (%)", L"Wie stark das Spiel Gegner abbremst, die weit vor dir liegen. 0 = niemand wartet, 100 = wie im Originalspiel.",
     L"Sprache", L"Sprache dieser Seite. Automatisch folgt der Sprache des Spiels.", L"Ja", L"Nein", L"Automatisch", L"Standard: ", L"ZURÜCK", L"STANDARD WIEDERHERSTELLEN", L"Eine andere Mod steuert dies bereits, Änderungen hier haben daher keine Wirkung."},
    {L"Polski", L"Limit prędkości rywali", L"Ogranicza każdego rywala do prędkości maksymalnej jego własnego samochodu, więc nikt nie wyprzedzi cię z prędkością, której jego auto nie osiąga. Twój samochód nigdy nie jest zmieniany.",
     L"Dodatkowa moc rywali (%)", L"Moc silnika i przyczepność, które gra daje rywalom ponad możliwości ich samochodów, także po to, by cię dogonili. 0 = brak, 100 = jak w oryginalnej grze.",
     L"Czekanie na ciebie (%)", L"Jak mocno gra spowalnia rywali, którzy są daleko przed tobą. 0 = nikt nie czeka, 100 = jak w oryginalnej grze.",
     L"Język", L"Język tej strony. Opcja automatyczna używa języka gry.", L"Tak", L"Nie", L"Automatycznie", L"Domyślnie: ", L"WSTECZ", L"PRZYWRÓĆ DOMYŚLNE", L"Inny mod już tym steruje, więc zmiany tutaj nie mają wpływu."},
    {L"Русский", L"Ограничение скорости соперников", L"Удерживает каждого соперника на максимальной скорости его машины, чтобы никто не обгонял вас со скоростью, которой у машины нет. Ваша машина не меняется.",
     L"Доп. мощность соперников (%)", L"Мощность и сцепление, которые игра даёт соперникам сверх возможностей их машин, в том числе чтобы догнать вас. 0 = нет, 100 = как в оригинальной игре.",
     L"Ждать вас (%)", L"Насколько игра замедляет соперников, которые ушли далеко вперёд. 0 = никто не ждёт, 100 = как в оригинальной игре.",
     L"Язык", L"Язык этой страницы. «Авто» следует языку игры.", L"Да", L"Нет", L"Авто", L"По умолчанию: ", L"НАЗАД", L"ПО УМОЛЧАНИЮ", L"Этим уже управляет другой мод, поэтому изменения здесь не действуют."},
    {L"日本語", L"ライバルの速度制限", L"各ライバルを自分の車の最高速度までに制限します。車の性能を超えた速度で追い抜かれることはありません。あなたの車には一切影響しません。",
     L"ライバルの追加パワー (%)", L"車の本来の性能に加えて、ゲームがライバルに与えるエンジンパワーとグリップです。あなたに追いつくための分も含みます。0 = なし、100 = 元のゲームと同じ。",
     L"あなたを待つ (%)", L"はるか前方にいるライバルをゲームがどれだけ減速させるかを決めます。0 = 誰も待たない、100 = 元のゲームと同じ。",
     L"言語", L"このページの言語です。「自動」ではゲームの言語に従います。", L"はい", L"いいえ", L"自動", L"初期設定：", L"戻る", L"初期設定に戻す", L"別のMODがすでにこの項目を制御しているため、ここで変更しても効果はありません。"},
    {L"한국어", L"상대 차량 속도 제한", L"각 상대를 자기 차량의 최고 속도로 제한하여, 차량 성능을 넘는 속도로 추월당하지 않게 합니다. 내 차량은 절대 변경되지 않습니다.",
     L"상대의 추가 출력 (%)", L"게임이 상대에게 차량 성능 이상으로 주는 엔진 출력과 접지력입니다. 나를 따라잡기 위한 것도 포함됩니다. 0 = 없음, 100 = 원래 게임과 동일.",
     L"나를 기다리기 (%)", L"나보다 훨씬 앞선 상대를 게임이 얼마나 감속시키는지 정합니다. 0 = 아무도 기다리지 않음, 100 = 원래 게임과 동일.",
     L"언어", L"이 페이지의 언어입니다. 자동은 게임 언어를 따릅니다.", L"예", L"아니요", L"자동", L"기본값: ", L"뒤로", L"기본값 복원", L"다른 모드가 이미 이 항목을 제어하고 있어 여기서 변경해도 효과가 없습니다."},
    {L"简体中文", L"限制对手车速", L"将每个对手的车速限制在其车辆自身的最高速度，不会有人以车辆本不具备的速度超过你。你的车不受任何影响。",
     L"对手额外动力 (%)", L"游戏在对手车辆原有性能之外额外给予的动力和抓地力，包括用来追赶你的部分。0 = 没有，100 = 与原版游戏相同。",
     L"等待你 (%)", L"当对手远远领先于你时，游戏让其减速的程度。0 = 没有人等你，100 = 与原版游戏相同。",
     L"语言", L"此页面的语言。“自动”会跟随游戏的语言。", L"是", L"否", L"自动", L"默认：", L"返回", L"恢复默认", L"另一个模组已在控制此项，在这里更改不会生效。"},
    {L"繁體中文", L"限制對手車速", L"將每個對手的車速限制在其車輛本身的最高速度，不會有人以車輛本來沒有的速度超越你。你的車完全不受影響。",
     L"對手額外動力 (%)", L"遊戲在對手車輛原有性能之外額外給予的動力和抓地力，包括用來追上你的部分。0 = 沒有，100 = 與原版遊戲相同。",
     L"等待你 (%)", L"當對手遙遙領先你時，遊戲讓其減速的程度。0 = 沒有人等你，100 = 與原版遊戲相同。",
     L"語言", L"此頁面的語言。「自動」會跟隨遊戲的語言。", L"是", L"否", L"自動", L"預設：", L"返回", L"恢復預設", L"另一個模組已在控制此項目，在這裡更改不會生效。"}};

std::atomic<int> g_choice{0};   // 0 = automatic, 1.. = kCodes
std::atomic<int> g_auto{0};     // what automatic means right now
int current() { return g_choice ? g_choice - 1 : g_auto.load(); }
const wchar_t* text(Text t) { return kText[current()][t]; }

uint32_t hash(const char* s) {  // the game names languages by this hash of the locale, such as "pt-br"
    uint32_t h = 0;
    for (; *s; ++s) { h += uint8_t(*s >= 'A' && *s <= 'Z' ? *s + 32 : *s); h += h << 10; h ^= h >> 6; }
    h += h << 3; h ^= h >> 11; return h + (h << 15);
}
int localeLanguage(const std::string& base, const std::string& region) {  // lower case; -1: not one of ours
    if (base == "es") return region.empty() || region == "es" ? ES : ES_419;
    if (base == "zh") return region == "tw" || region == "hk" || region == "mo" || region == "cht" || region.rfind("hant", 0) == 0 ? ZH_TW : ZH;
    for (int i = 0; i < COUNT; ++i) if (base == kCodes[i]) return i;
    return -1;
}
int fromGame(uint32_t v) {  // the game only gives the hash, so the locales it may stand for are tried one by one
    static const char* const kBases[] = {"en", "pt", "es", "fr", "it", "de", "pl", "ru", "ja", "ko", "zh"};
    static const char* const kRegions[] = {"", "us", "gb", "au", "ca", "nz", "ie", "hk", "sg", "in", "za", "ae", "il", "sa", "cz", "hu", "sk", "gr", "br", "pt", "es", "mx", "419", "ar", "cl", "co", "pe",
        "fr", "be", "ch", "lu", "it", "de", "at", "pl", "ru", "jp", "kr", "cn", "tw", "mo", "hans", "hant", "chs", "cht", "hans-cn", "hans-sg", "hant-tw", "hant-hk", "hant-mo"};
    for (const char* b : kBases) for (const char* r : kRegions) for (const char* sep : {"-", "_"})
        if (hash((*r ? std::string(b) + sep + r : std::string(b)).c_str()) == v) return localeLanguage(b, r);
    return -1;
}
int fromTag(const std::wstring& tag) {  // "pt-BR", "zh-Hant-TW", "es_MX"
    std::string s;
    for (wchar_t c : tag) s += c == L'_' ? '-' : c >= 'A' && c <= 'Z' ? char(c + 32) : c < 128 ? char(c) : '?';
    const size_t p = s.find('-');
    return localeLanguage(s.substr(0, p), p == std::string::npos ? "" : s.substr(p + 1));
}
int fromWindows() {  // English when Windows is in a language the page does not have
    wchar_t tag[LOCALE_NAME_MAX_LENGTH]{};
    if (!LCIDToLocaleName(MAKELCID(GetUserDefaultUILanguage(), SORT_DEFAULT), tag, LOCALE_NAME_MAX_LENGTH, 0)) return EN;
    return std::max(int(EN), fromTag(tag));
}
void follow(uint32_t gameValue) {
    static uint32_t last = 0;
    if (!gameValue || gameValue == last) return;
    last = gameValue;
    const int l = fromGame(gameValue);
    g_auto = l < 0 ? fromWindows() : l;
    core::log("language: the game reports %08X%s, automatic is %s", gameValue, l < 0 ? " (unknown, using the one of Windows)" : "", kCodes[g_auto]);
}
void start() {  // any other text in the file means automatic
    g_auto = fromWindows();
    g_choice = fromTag(core::readText(L"page", L"language", L"auto")) + 1;
}
void choose(int c) {
    g_choice = std::clamp(c, 0, int(COUNT));
    const std::string v = g_choice ? kCodes[g_choice - 1] : "auto";
    core::writeText(L"page", L"language", std::wstring(v.begin(), v.end()));
}
}  // namespace lang
