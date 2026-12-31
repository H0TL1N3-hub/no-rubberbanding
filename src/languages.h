// The texts of this mod, in the thirteen languages of the game, in the order of shared_menu::Language. The texts of the page itself are in shared_menu.h.
#pragma once
#include "core.h"
#include "shared_menu.h"
namespace lang {
enum Text { RACES, CAP, CAP_HELP, EXTRA, EXTRA_HELP, WAIT, WAIT_HELP, TEXTS };
const wchar_t* const kText[shared_menu::LANGUAGES][TEXTS] = {
    {L"RACES", L"Speed limit for rivals", L"Holds each rival at the top speed of its own car, so nobody flies past you with speed the car does not have. Your car is never touched.",
     L"Rivals' extra power (%)", L"Engine power and grip the game gives rivals on top of what their cars have, including to catch up with you. 0 = none, 100 = like the original game.",
     L"Wait for you (%)", L"How much the game slows down rivals who are far ahead of you. 0 = nobody waits, 100 = like the original game."},
    {L"CORRIDAS", L"Limite de velocidade dos rivais", L"Segura cada rival na velocidade máxima do próprio carro, para ninguém passar por você com uma velocidade que o carro não tem. O seu carro nunca é alterado.",
     L"Força extra dos rivais (%)", L"Motor e aderência a mais que o jogo dá aos rivais, inclusive para te alcançar. 0 = nenhuma, 100 = como o jogo original.",
     L"Esperar por você (%)", L"Quanto o jogo freia quem está muito à sua frente. 0 = ninguém espera, 100 = como o jogo original."},
    {L"CARRERAS", L"Límite de velocidad de los rivales", L"Mantiene a cada rival en la velocidad máxima de su propio coche, así nadie te adelanta con una velocidad que el coche no tiene. Tu coche nunca se toca.",
     L"Potencia extra de los rivales (%)", L"Motor y agarre que el juego da a los rivales por encima de lo que tienen sus coches, también para alcanzarte. 0 = nada, 100 = como el juego original.",
     L"Esperarte (%)", L"Cuánto frena el juego a los rivales que van muy por delante de ti. 0 = nadie espera, 100 = como el juego original."},
    {L"CARRERAS", L"Límite de velocidad de los rivales", L"Mantiene a cada rival en la velocidad máxima de su propio auto, así nadie te adelanta con una velocidad que el auto no tiene. Tu auto nunca se toca.",
     L"Potencia extra de los rivales (%)", L"Motor y agarre que el juego da a los rivales por encima de lo que tienen sus autos, también para alcanzarte. 0 = nada, 100 = como el juego original.",
     L"Esperarte (%)", L"Cuánto frena el juego a los rivales que van muy por delante de ti. 0 = nadie espera, 100 = como el juego original."},
    {L"COURSES", L"Limite de vitesse des rivaux", L"Maintient chaque rival à la vitesse maximale de sa propre voiture : personne ne vous double avec une vitesse que sa voiture n’a pas. Votre voiture n’est jamais modifiée.",
     L"Puissance en plus des rivaux (%)", L"Puissance et adhérence que le jeu donne aux rivaux en plus de ce que leurs voitures ont, y compris pour vous rattraper. 0 = aucune, 100 = comme le jeu d’origine.",
     L"Vous attendre (%)", L"À quel point le jeu ralentit les rivaux loin devant vous. 0 = personne n’attend, 100 = comme le jeu d’origine."},
    {L"GARE", L"Limite di velocità dei rivali", L"Mantiene ogni rivale alla velocità massima della propria auto, così nessuno ti supera con una velocità che la sua auto non ha. La tua auto non viene mai modificata.",
     L"Potenza extra dei rivali (%)", L"Potenza e aderenza che il gioco dà ai rivali oltre a quelle delle loro auto, anche per raggiungerti. 0 = nessuna, 100 = come nel gioco originale.",
     L"Aspettarti (%)", L"Quanto il gioco rallenta i rivali molto più avanti di te. 0 = nessuno aspetta, 100 = come nel gioco originale."},
    {L"RENNEN", L"Tempolimit für Gegner", L"Begrenzt jeden Gegner auf die Höchstgeschwindigkeit seines eigenen Autos, damit dich niemand mit einem Tempo überholt, das sein Auto gar nicht erreicht. Dein Auto bleibt immer unverändert.",
     L"Zusatzleistung der Gegner (%)", L"Motorleistung und Grip, die das Spiel den Gegnern zusätzlich zu ihren Autos gibt, auch um dich einzuholen. 0 = keine, 100 = wie im Originalspiel.",
     L"Auf dich warten (%)", L"Wie stark das Spiel Gegner abbremst, die weit vor dir liegen. 0 = niemand wartet, 100 = wie im Originalspiel."},
    {L"WYŚCIGI", L"Limit prędkości rywali", L"Ogranicza każdego rywala do prędkości maksymalnej jego własnego samochodu, więc nikt nie wyprzedzi cię z prędkością, której jego auto nie osiąga. Twój samochód nigdy nie jest zmieniany.",
     L"Dodatkowa moc rywali (%)", L"Moc silnika i przyczepność, które gra daje rywalom ponad możliwości ich samochodów, także po to, by cię dogonili. 0 = brak, 100 = jak w oryginalnej grze.",
     L"Czekanie na ciebie (%)", L"Jak mocno gra spowalnia rywali, którzy są daleko przed tobą. 0 = nikt nie czeka, 100 = jak w oryginalnej grze."},
    {L"ГОНКИ", L"Ограничение скорости соперников", L"Удерживает каждого соперника на максимальной скорости его машины, чтобы никто не обгонял вас со скоростью, которой у машины нет. Ваша машина не меняется.",
     L"Доп. мощность соперников (%)", L"Мощность и сцепление, которые игра даёт соперникам сверх возможностей их машин, в том числе чтобы догнать вас. 0 = нет, 100 = как в оригинальной игре.",
     L"Ждать вас (%)", L"Насколько игра замедляет соперников, которые ушли далеко вперёд. 0 = никто не ждёт, 100 = как в оригинальной игре."},
    {L"レース", L"ライバルの速度制限", L"各ライバルを自分の車の最高速度までに制限します。車の性能を超えた速度で追い抜かれることはありません。あなたの車には一切影響しません。",
     L"ライバルの追加パワー (%)", L"車の本来の性能に加えて、ゲームがライバルに与えるエンジンパワーとグリップです。あなたに追いつくための分も含みます。0 = なし、100 = 元のゲームと同じ。",
     L"あなたを待つ (%)", L"はるか前方にいるライバルをゲームがどれだけ減速させるかを決めます。0 = 誰も待たない、100 = 元のゲームと同じ。"},
    {L"레이스", L"상대 차량 속도 제한", L"각 상대를 자기 차량의 최고 속도로 제한하여, 차량 성능을 넘는 속도로 추월당하지 않게 합니다. 내 차량은 절대 변경되지 않습니다.",
     L"상대의 추가 출력 (%)", L"게임이 상대에게 차량 성능 이상으로 주는 엔진 출력과 접지력입니다. 나를 따라잡기 위한 것도 포함됩니다. 0 = 없음, 100 = 원래 게임과 동일.",
     L"나를 기다리기 (%)", L"나보다 훨씬 앞선 상대를 게임이 얼마나 감속시키는지 정합니다. 0 = 아무도 기다리지 않음, 100 = 원래 게임과 동일."},
    {L"竞速", L"限制对手车速", L"将每个对手的车速限制在其车辆自身的最高速度，不会有人以车辆本不具备的速度超过你。你的车不受任何影响。",
     L"对手额外动力 (%)", L"游戏在对手车辆原有性能之外额外给予的动力和抓地力，包括用来追赶你的部分。0 = 没有，100 = 与原版游戏相同。",
     L"等待你 (%)", L"当对手远远领先于你时，游戏让其减速的程度。0 = 没有人等你，100 = 与原版游戏相同。"},
    {L"競速", L"限制對手車速", L"將每個對手的車速限制在其車輛本身的最高速度，不會有人以車輛本來沒有的速度超越你。你的車完全不受影響。",
     L"對手額外動力 (%)", L"遊戲在對手車輛原有性能之外額外給予的動力和抓地力，包括用來追上你的部分。0 = 沒有，100 = 與原版遊戲相同。",
     L"等待你 (%)", L"當對手遙遙領先你時，遊戲讓其減速的程度。0 = 沒有人等你，100 = 與原版遊戲相同。"}};
const wchar_t* text(Text t, const char* code) { return kText[shared_menu::fromCode(code)][t]; }
}  // namespace lang
