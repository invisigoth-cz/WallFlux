# Tapeta pod ikonami Plasmy, se Stargate — návrh

2. 12. 2026, ve VM. Domluveno s uživatelem v rozhovoru téhož dne. Co je
**[moje volba]**, navrhl stavitel; ostatní řekl, vybral nebo odsouhlasil
uživatel.

## Záměr

Dnes tapeta WallFluxu na Plasmě zakrývá ikony, složky a widgety plochy
(„Known limitation“ v CLAUDE.md): Plasma kreslí plochu do jednoho okna a naše
vrstva leží nad ním. A interaktivní tapety, jako *Stargate Dialing Computer*
(web, 1795132779 — symboly a iris mají `onclick`, hover mění vzhled), nejdou
ovládat, protože povrchy tapety neberou vstup a brát nesmějí.

Uživatel chce ikony Plasmy nad tapetou a kliky na prázdnou plochu v tapetě.
Obrací to dvě usazená rozhodnutí — „tray je celé rozhraní, ne plugin Plasmy“
a přijaté omezení o ikonách — na jeho žádost. Je to podle něj poslední velká
funkce.

## Co pokus 2. 12. změřil (Plasma 6.8.3, KWin 6.8.3, Qt 6.12.1)

- **Okno plochy jde zprůhlednit zevnitř.** Wallpaper plugin nastaví
  `Window.window.color = "transparent"` (`DesktopView` má `#000000`). Obsah
  okna je pak průhledný, ikony zůstávají kreslené.
- **Kompozitor ho dál bere jako neprůhledné.** Qt okno, které vzniklo
  s neprůhlednou barvou, nahlásí neprůhlednou oblast a pozdější změna barvy
  ji nezruší (ověřeno vlastním oknem „černé, pak transparent“). Zrušit jde
  jen soukromým API QtWaylandClient — zamítnuto, rozbije se s každým Qt.
  **KWin `opacity = 0.99` na okně plochy plasmashellu** donutí prolínání:
  podklad celý, ikony naplno, okem nerozeznatelné od 1.0.
- **Pořadí:** okno plochy i vrstva `LayerBackground` jsou v KWinu `layer=0`;
  nahoře je to, co vzniklo později nebo bylo aktivováno (klik na plochu
  aktivuje plasmashell). Napevno zatím nezajištěno.
- **Kliky:** `PointHandler` v položce nad celou plochou (`parent:
  Window.contentItem`, vysoké `z`) vidí každý stisk a pohyb a nic nebere —
  ikony, výběr tažením i menu Plasmy fungují dál. Kam klik šel, se pozná
  jako ve `FolderView.qml` samotné Plasmy: `FolderView.hoveredItem &&
  !hoveredItem.blank` je ikona, bod v `*AppletContainer*` je widget, jinak
  prázdná plocha. Ověřeno uživatelovými kliky.
- Plugin umí D-Bus: `org.kde.plasma.workspace.dbus` (`asyncCall`,
  `DBusServiceWatcher`).

## Cíle

1. Na Plasmě jsou ikony, složky a widgety plochy **nad** tapetou WallFluxu,
   na každém monitoru.
2. Levý klik na **prázdnou plochu** dojde do tapety — u webové tapety jako
   skutečný klik a pohyb myši (Stargate: symboly, iris, hover). Klik na
   ikonu nebo widget dál patří jen Plasmě; pravý klik taky (menu plochy)
   **[moje volba]**.
3. Když WallFlux nehraje (Off, neběží, spadl), má Plasma **své vlastní
   nastavení plochy zpátky** — u uživatele prezentaci obrázků ze složek
   s intervalem, jinde obrázek nebo cokoli, co tam bylo. Žádný obrázek si
   WallFlux nepamatuje ani nekreslí (uživatel 2. 12.: „nemusíme kvůli tomu
   dělat další práci“; zapamatovaný jeden obrázek by prezentaci zastavil).
4. Režim se na Plasmě **zapne sám** při prvním spuštění nové verze;
   v Nastavení je vypínač, který vrátí plochu jako dnes. Odinstalace
   z Nastavení vrátí původní tapetu Plasmy.

## Ne-cíle

- Kliky do **scén** (Wallpaper Engine je scénám předává jako `cursorClick`
  apod.). Tahle práce doručí klik na povrch; scénám ho dát je samostatný
  krok, až bude scéna, která ho chce **[moje volba]**.
- Pravé tlačítko, kolečko a klávesnice v tapetě.
- Jiné kompozitory než KWin. Na wlroots (Hyprland, sway…) layer-shell
  stačí, a tam se nic nemění.
- Plugin v C++. Je jen QML, aby ho aktualizace Qt nerozbila **[moje volba]**.

## Anti-cíle (selhání, i kdyby to „fungovalo“)

- Černá plocha, kdykoli WallFlux nehraje, neběží nebo spadl.
- Prezentace obrázků Plasmy zastavená na jednom snímku.
- Ikona, widget nebo menu plochy, které přestane reagovat, nebo klik, který
  dojde do Plasmy i do tapety zároveň tam, kde nemá (na ikoně).
- Cokoli trvalého, co po odinstalaci WallFluxu zůstane rozbité na ploše.
- Změna pro někoho bez Plasmy.
- Tapeta pod ikonami, která blikne černě při zapnutí, přepnutí nebo Off.

## Návrh

### Plugin plochy `cz.invisigoth.wallflux` (QML, balíček ho veze)

Instaluje se do `/usr/share/plasma/wallpapers/cz.invisigoth.wallflux/`.
Na ploše Plasmy je **jen, když WallFlux na té obrazovce hraje**; jinak tam
je plugin, který tam měl uživatel (obrázek, prezentace…), se svým
nastavením nedotčeným. Na každém monitoru (každá plocha Plasmy má svou
instanci):

- **Nekreslí nic** a okno plochy přepne na průhledné, jednou při startu.
- **Hlídá, jestli WallFlux běží** (`DBusServiceWatcher` na jeho jméno na
  sběrnici). Když zmizí — spadl, byl zabit — vrátí na své ploše původní
  plugin sám (`evaluateScript` přes D-Bus), takže spadlý WallFlux nenechá
  černou plochu **[moje volba]**.
- **Posílá kliky:** posluchač nad plochou; levý stisk a puštění na prázdné
  ploše, a mezi nimi pohyb, pošle WallFluxu přes D-Bus se souřadnicemi
  v obrazovce a jejím jménem — jen když tam WallFlux hraje.

### WallFlux

- **Jméno na sběrnici** `cz.invisigoth.WallFlux` (dnes má jen unikátní),
  aby ho plugin našel a hlídal.
- **Objekt `/Desktop`** s voláními pro stisk, pohyb a puštění. Přijme je
  jen od plasmashellu — stejně jako `fromKWin` přijímá jen od KWinu.
  Ztlumení a pauza se nemění.
- **Doručení do tapety:** syntetická událost myši poslaná oknu povrchu té
  obrazovky (`QCoreApplication::sendEvent` na `QQuickWindow`), které ji
  rozdá prvkům — webový pohled ji dostane jako skutečnou. Povrch dál
  `WindowTransparentForInput`, kompozitor mu nic nedává. Pohyb bez stisku
  (hover) bere ze stávajícího `Pointer` (KWin), jen u webové tapety a jen
  v režimu pod ikonami.
- **Vrstva:** v režimu pod ikonami `LayerBackground` místo `LayerBottom`,
  a KWin skript (stejný mechanismus jako `ScreenCover`/`Pointer`) drží okna
  plochy plasmashellu nad našimi povrchy (`workspace.constrain`) a těm, na
  kterých je náš plugin, nastaví `opacity` 0.99; ostatním a při konci
  vrátí 1.0 (viz Změřeno, bod 2). Jak přesně držet
  pořadí (`workspace.constrain`, aktivace, nebo jen pořadí vzniku) se
  **změří jako první krok** — viz Rizika.
- **Přepínání pluginu** (`evaluateScript`, pro plochu té obrazovky): když
  tam tapeta začne hrát, zapamatuje si plugin, který tam byl, a přepne na
  náš; když přestane (Off, konec WallFluxu), vrátí zapamatovaný. Nastavení
  původního pluginu Plasma drží ve vlastní skupině, takže se nepřepisuje.
  Přepnutí na náš plugin se nechá na moment, kdy je tapeta nakreslená.
  Přepínání mezi tapetami Plasmy netýká.
- **Režim pod ikonami** je zapnutý sám na Plasmě; vypínač v Nastavení
  (Performance / Display, vedle „Follow the mouse“) ho vypne a WallFlux
  pak dělá, co dnes (`LayerBottom`, plugin se nepřepíná).
- **Odinstalace z Nastavení** nejdřív vrátí původní tapetu Plasmy, pak
  spustí odinstalaci jako dnes.

## Rizika a co se změří dřív, než se staví dál

1. **Pořadí vrstev napevno** — po přihlášení, restartu plasmashellu,
   připojení monitoru, spuštění WallFluxu po Plasmě i před ní.
2. **Přepnutí pluginu bez bliknutí** — z obrázku/prezentace na náš
   a zpátky; jak rychle a jestli Plasma mezi nimi neukáže černou.
3. **Syntetický klik** opravdu spustí `onclick` a `:hover` ve webovém
   pohledu v okně, které je pro kompozitor průhledné pro vstup.
4. **Co Plasma ukáže, když plugin zmizí** (`pacman -R` bez Nastavení):
   chybová hláška, nebo černá? Podle toho se rozhodne, jestli `install.sh`
   a Uninstall musí plochu vracet i jinou cestou.
5. **Výkon** prolínání plochy v 0.99 — na VM i na reálném stroji.

## Změřeno po schválení návrhu (2. 12.)

1. **Pořadí vrstev drží** trvalý KWin skript: při startu a na každé nové
   okno (`windowAdded`) dá `workspace.constrain(náš, plocha Plasmy)` a ploše
   `opacity` 0.99. Ověřeno: povrch vzniklý po Plasmě, povrch zavřený
   a znovu otevřený (Off → zapnutí), restart plasmashellu. Připojení
   monitoru ve VM nezkoušeno, jde stejnou cestou (`windowAdded`).
   **Po vyložení skriptu zůstane 0.99** — WallFlux ji vrací sám.
2. **Přepnutí pluginu neblikne černě** — pět cyklů obrázek → náš plugin →
   obrázek, s podkladem pod plochou, uživatel sledoval očima. **Ale 0.99
   nad obrázkem prosvítá**: nápis podkladu slabě vidět (max 3 úrovně
   z 255 při 0.99, 0 při 1.0). Takže **0.99 jen, když je na té ploše náš
   plugin**; při vypnutí pořadí: plugin zpět → počkat na načtení → 1.0 →
   schovat povrch (1.0 dřív, než se obrázek načte, by bliklo černě).

3. **Syntetický klik došel.** Pokusný program: okno s
   `WindowTransparentForInput`, v něm `WebEngineView` se Stargate, události
   myši poslané `QCoreApplication::sendEvent` oknu. Klik na iris ji zavřel
   (`close`, zpráva „CLOSED“). **`:hover` chce proud pohybů**: jeden skok
   na místo nestačil, jedenáct kroků ano — `Pointer` jich posílá šedesát
   za sekundu, takže v programu to tak bude.
4. **Chybějící plugin = černá plocha**, bez hlášky, ikony zůstanou
   (`Error loading the wallpaper, no valid package loaded`). Proto náš
   plugin na ploše jen, když tapeta hraje; vrací ho WallFlux (konec, Off,
   Uninstall) i plugin sám, když WallFlux neběží — i po tvrdém vypnutí,
   při dalším přihlášení. Původní plugin si pamatuje ve vlastním nastavení,
   aby to uměl sám. Černá zůstane jen po `pacman -R` *a* tvrdém konci
   během hraní.
5. **Výkon:** KWin s animací 60 fps na celé obrazovce, VM (virgl),
   3 × 15 s: dnes (tapeta nad plochou) 5,1–5,2 % CPU, nově (pod plochou
   v 0.99) 5,3–5,8 %. GPU ve VM změřit nejde; na reálném stroji ověřit.
   Pozor při měření: obrazovka se po nečinnosti zamkne a KWin pak nekreslí
   (0,2 %) — `kde-inhibit --screenSaver`.

## Jak se to ověří

- Testy (QtTest) pro to, co je v C++: přijetí volání jen od plasmashellu,
  převod souřadnic na obrazovku, doručení kliku do okna (webový pohled
  v testu dostane `click`).
- `qmllint` na plugin i na změněné QML.
- Uživatel ve VM: ikony nad tapetou, Stargate se ovládá, Off vrátí
  prezentaci / obrázek Plasmy,
  vypínač vrátí plochu jako dnes, klik na ikonu a pravý klik dělají to, co
  dřív. Pak totéž na reálném stroji.
