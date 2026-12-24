#!/usr/bin/env python3
"""Texts of the iPair plugin and of the messages of the core.

One line per text, in the order of IDS, for every language of Rockbox that
has a translation. Writes
    apps/plugins/ipair_lang.h       the plugin
    apps/iap/iap-plab-lang.h        "iPair plugged in" and so on, in the core
Usage: mklang.py <rockbox source dir>
"""
import re, sys

IDS = """
YOUR_DEVICE PLAYING_ON CONNECTED_TO CONNECTING_TO SEARCHING NOT_CONNECTED
NO_DEVICE NO BUSY NEEDS_SOFTWARE NO_ANSWER FAILED ORIGINAL MORE_BASS
CLEAR_VOCALS CLASSICAL CUSTOM STOP_WAITING NOT_CONNECTED_TO PAIRING_RETRY
FORGET_Q FORGET SWITCH_Q FIND DISCONNECTING NOT_DISCONNECTED SEARCH_AGAIN
FIND_DEVICES TURN_ON_PAIRING N_FOUND CHOOSE NOTHING_FOUND
DISCONNECT CONNECT FIND_ANOTHER FORGET_SAVED DISCONNECTED_FROM DEEP BASS VOICE
BRIGHT TREBLE OFF FULLER_LONG FULLER SOUND WHEEL_STYLE WHEEL_ADJUST WHEEL_HZ
BANDS SELECT_DONE SELECT_HZ RESET_Q RESET NEVER N_MIN AUTO_OFF OFF_AFTER
ALWAYS_ON SELECT_SAVE MENU_CANCEL SAVED MODEL SOFTWARE NOT_PLAYING PLUGIN ABOUT
LOOK DARK LIGHT SETTINGS CONNECTING_IPAIR PLUG_IN ONE_MOMENT FOUND_BY_ITSELF
PLUGGED_IN NEEDS_UPDATE UPDATE_HOW
""".split()
CORE = "CONNECTED DISCONNECTED UNPLUGGED PLUGGED".split()

# name in the C code, .lang files of Rockbox that use it, texts
LANGS = []
def lang(code, files, texts):
    LANGS.append((code, files.split(), texts.strip().split("\n")))

lang("en", "english", """
Your device
Playing on
Connected to
Connecting to
Searching
Not connected
No device yet
No
iPair is busy, try again in a moment
This iPair needs a software update
iPair is not responding
That did not work, try again
Original
More bass
Clear vocals
Classical
Custom
Menu: stop waiting
Could not connect to
Turn on pairing mode, then try again
Forget %s?
Forget
Disconnect %s to find another device?
Find
Disconnecting
Could not disconnect, try again
Search again
Find devices
Turn on pairing mode
%d found
Choose one to connect
Nothing found
Disconnect
Connect
Find another device
Forget saved device
Disconnected %s
Deep
Bass
Voice
Bright
Treble
Off
Fuller at low volume
Fuller
Sound
Wheel: style
Wheel: adjust
Wheel: Hz
bands
Select: done
Select: Hz
Reset the sound to default?
Reset
Never
%d min
Auto off
iPair turns off after %d min without music.
iPair stays on while the iPod powers it.
Select: save
Menu: cancel
Saved
Model
Software
Not playing
Plugin
About
Look
Dark
Light
Settings
Connecting to iPair
Plug in your iPair
One moment
It is found by itself, nothing to press.
Plugged in
Needs update
Update your iPair with the iPair app to set the sound here
Connected
Disconnected
iPair unplugged
iPair plugged in
""")

lang("vi", "vietnamese", """
Thiết bị của bạn
Đang phát ra
Đã nối với
Đang nối tới
Đang tìm
Chưa kết nối
Chưa có thiết bị
Không
iPair đang bận, chờ chút rồi thử lại
iPair này cần cập nhật phần mềm
iPair không trả lời
Chưa làm được, thử lại nhé
Gốc
Thêm bass
Rõ giọng hát
Cổ điển
Tự chỉnh
Menu: không chờ nữa
Không nối được với
Bật chế độ ghép đôi rồi thử lại
Quên %s?
Quên
Tạm ngắt %s để tìm thiết bị khác?
Tìm
Đang ngắt
Chưa ngắt được, thử lại nhé
Tìm lại
Tìm thiết bị
Hãy bật ghép đôi
Thấy %d thiết bị
Chọn thiết bị để nối
Không thấy thiết bị
Ngắt kết nối
Kết nối
Tìm thiết bị khác
Quên thiết bị đã lưu
Đã ngắt %s
Sâu
Trầm
Giọng
Sáng
Cao
Tắt
Bù tiếng khi nghe nhỏ
Bù tiếng
Âm thanh
Xoay: đổi kiểu
Xoay: chỉnh
Xoay: đổi Hz
cột
Giữa: xong
Giữa: Hz
Đưa âm thanh về mặc định?
Mặc định
Không tự tắt
%d phút
Tự tắt
iPair tự tắt sau %d phút không có nhạc.
iPair luôn bật khi iPod còn cấp điện.
Giữa: lưu
Menu: bỏ
Đã lưu
Tên máy
Phần mềm
Chưa phát
Bản plugin
Thông tin
Màu nền
Tối
Sáng
Cài đặt
Đang nối với iPair
Cắm iPair vào iPod
Chờ một chút
Máy tự nhận, không cần bấm gì thêm.
Đã cắm vào iPod
Cần cập nhật
Cập nhật iPair bằng app iPair để chỉnh âm thanh ở đây
Đã kết nối
Đã ngắt kết nối
Đã rút iPair
Đã cắm iPair
""")

lang("de", "deutsch", """
Dein Gerät
Wiedergabe auf
Verbunden mit
Verbinde mit
Suche
Nicht verbunden
Noch kein Gerät
Nein
iPair ist beschäftigt, gleich noch einmal versuchen
Dieser iPair braucht ein Software-Update
iPair antwortet nicht
Hat nicht geklappt, bitte noch einmal versuchen
Original
Mehr Bass
Klare Stimme
Klassik
Eigener
Menu: nicht mehr warten
Keine Verbindung mit
Kopplungsmodus einschalten, dann noch einmal versuchen
%s vergessen?
Vergessen
%s trennen, um ein anderes Gerät zu suchen?
Suchen
Trenne
Trennen nicht möglich, bitte noch einmal versuchen
Neu suchen
Geräte suchen
Kopplung einschalten
%d gefunden
Bitte wählen
Nichts gefunden
Trennen
Verbinden
Anderes Gerät suchen
Gerät vergessen
%s getrennt
Tief
Bass
Stimme
Klar
Höhen
Aus
Voller bei leiser Musik
Voller
Klang
Rad: Stil
Rad: ändern
Rad: Hz
Bänder
Mitte: fertig
Mitte: Hz
Klang auf Standard zurücksetzen?
Zurück
Nie
%d Min.
Ausschalten
iPair geht nach %d Min. ohne Musik aus.
iPair bleibt an, solange der iPod Strom liefert.
Mitte: sichern
Menu: abbrechen
Gesichert
Modell
Software
Keine Wiedergabe
Plugin
Info
Farben
Dunkel
Hell
Einstellungen
Verbinde mit iPair
iPair einstecken
Einen Moment
Er wird von selbst erkannt.
Eingesteckt
Update nötig
Aktualisiere den iPair mit der iPair-App, um den Klang hier einzustellen
Verbunden
Getrennt
iPair entfernt
iPair eingesteckt
""")

lang("fr", "francais", """
Votre appareil
Lecture sur
Connecté à
Connexion à
Recherche
Non connecté
Aucun appareil
Non
iPair est occupé, réessayez dans un instant
Cet iPair doit être mis à jour
iPair ne répond pas
Cela n'a pas marché, réessayez
Original
Plus de basses
Voix claire
Classique
Perso
Menu : ne plus attendre
Connexion impossible à
Activez le mode appairage, puis réessayez
Oublier %s ?
Oublier
Déconnecter %s pour chercher un autre appareil ?
Chercher
Déconnexion
Déconnexion impossible, réessayez
Relancer
Chercher un appareil
Activez l'appairage
%d trouvé(s)
Choisissez un appareil
Aucun appareil trouvé
Déconnecter
Connecter
Autre appareil
Oublier un appareil
%s déconnecté
Grave
Basse
Voix
Clair
Aigu
Non
Plus riche à bas volume
Plus riche
Son
Molette : style
Molette : régler
Molette : Hz
bandes
Centre : fini
Centre : Hz
Remettre le son par défaut ?
Remettre
Jamais
%d min
Arrêt auto
iPair s'éteint après %d min sans musique.
iPair reste allumé tant que l'iPod l'alimente.
Centre : garder
Menu : annuler
Enregistré
Modèle
Logiciel
Pas de lecture
Plugin
Infos
Couleurs
Sombre
Clair
Réglages
Connexion à iPair
Branchez votre iPair
Un instant
Il est reconnu tout seul.
Branché
À mettre à jour
Mettez l'iPair à jour avec l'app iPair pour régler le son ici
Connecté
Déconnecté
iPair débranché
iPair branché
""")

lang("es", "espanol", """
Tu dispositivo
Sonando en
Conectado a
Conectando a
Buscando
Sin conexión
Ningún dispositivo
No
iPair está ocupado, prueba en un momento
Este iPair necesita una actualización
iPair no responde
No ha funcionado, prueba otra vez
Original
Más graves
Voz clara
Clásica
Propio
Menu: no esperar más
No se pudo conectar a
Activa el modo de emparejamiento y prueba otra vez
¿Olvidar %s?
Olvidar
¿Desconectar %s para buscar otro dispositivo?
Buscar
Desconectando
No se pudo desconectar, prueba otra vez
Buscar otra vez
Buscar dispositivos
Activa el emparejado
%d encontrados
Elige dispositivo
Nada encontrado
Desconectar
Conectar
Buscar otro
Olvidar guardado
%s desconectado
Bajo
Grave
Voz
Claro
Agudo
No
Más cuerpo a bajo volumen
Más cuerpo
Sonido
Rueda: estilo
Rueda: ajustar
Rueda: Hz
bandas
Centro: listo
Centro: Hz
¿Volver al sonido original?
Volver
Nunca
%d min
Autoapagado
iPair se apaga tras %d min sin música.
iPair sigue encendido mientras el iPod le da corriente.
Centro: guardar
Menu: cancelar
Guardado
Modelo
Software
Sin música
Plugin
Información
Colores
Oscuro
Claro
Ajustes
Conectando con iPair
Conecta tu iPair
Un momento
Se reconoce solo, no hay que pulsar nada.
Enchufado
Actualizar
Actualiza el iPair con la app iPair para ajustar el sonido aquí
Conectado
Desconectado
iPair desenchufado
iPair enchufado
""")

lang("it", "italiano", """
Il tuo dispositivo
In riproduzione su
Connesso a
Connessione a
Ricerca
Non connesso
Nessun dispositivo
No
iPair è occupato, riprova tra poco
Questo iPair va aggiornato
iPair non risponde
Non ha funzionato, riprova
Originale
Più bassi
Voce chiara
Classica
Personale
Menu: non aspettare
Impossibile connettersi a
Attiva l'abbinamento e riprova
Dimenticare %s?
Dimentica
Disconnettere %s per cercare un altro dispositivo?
Cerca
Disconnessione
Impossibile disconnettere, riprova
Cerca ancora
Cerca dispositivi
Attiva l'abbinamento
%d trovati
Scegli dispositivo
Nessun risultato
Disconnetti
Connetti
Cerca un altro
Dimentica salvato
%s disconnesso
Sub
Bassi
Voce
Chiaro
Alti
No
Più pieno a basso volume
Più pieno
Suono
Ghiera: stile
Ghiera: regola
Ghiera: Hz
bande
Centro: fine
Centro: Hz
Ripristinare il suono originale?
Ripristina
Mai
%d min
Spegnimento
iPair si spegne dopo %d min senza musica.
iPair resta acceso finché l'iPod lo alimenta.
Centro: salva
Menu: annulla
Salvato
Modello
Software
Nessuna musica
Plugin
Info
Colori
Scuro
Chiaro
Impostazioni
Connessione a iPair
Collega il tuo iPair
Un momento
Viene riconosciuto da solo.
Collegato
Da aggiornare
Aggiorna iPair con l'app iPair per regolare il suono qui
Connesso
Disconnesso
iPair scollegato
iPair collegato
""")

lang("pt", "portugues portugues-brasileiro", """
Seu dispositivo
Tocando em
Conectado a
Conectando a
Procurando
Sem conexão
Nenhum dispositivo
Não
O iPair está ocupado, tente daqui a pouco
Este iPair precisa de atualização
O iPair não responde
Não funcionou, tente de novo
Original
Mais graves
Voz clara
Clássica
Próprio
Menu: parar de esperar
Não foi possível conectar a
Ative o modo de pareamento e tente de novo
Esquecer %s?
Esquecer
Desconectar %s para procurar outro dispositivo?
Procurar
Desconectando
Não foi possível desconectar, tente de novo
Procurar de novo
Procurar dispositivos
Ative o pareamento
%d encontrados
Escolha um
Nada encontrado
Desconectar
Conectar
Procurar outro
Esquecer salvo
%s desconectado
Sub
Grave
Voz
Claro
Agudo
Não
Mais cheio em volume baixo
Mais cheio
Som
Roda: estilo
Roda: ajustar
Roda: Hz
bandas
Centro: pronto
Centro: Hz
Voltar ao som original?
Voltar
Nunca
%d min
Desligar
O iPair desliga após %d min sem música.
O iPair fica ligado enquanto o iPod o alimenta.
Centro: salvar
Menu: cancelar
Salvo
Modelo
Software
Sem música
Plugin
Informações
Cores
Escuro
Claro
Ajustes
Conectando ao iPair
Conecte o seu iPair
Um momento
Ele é reconhecido sozinho.
Conectado ao iPod
Atualizar
Atualize o iPair com o app iPair para ajustar o som aqui
Conectado
Desconectado
iPair removido
iPair conectado
""")

lang("nl", "nederlands vlaams", """
Je apparaat
Speelt op
Verbonden met
Verbinden met
Zoeken
Niet verbonden
Nog geen apparaat
Nee
iPair is bezig, probeer het zo opnieuw
Deze iPair heeft een update nodig
iPair reageert niet
Dat lukte niet, probeer opnieuw
Origineel
Meer bas
Heldere stem
Klassiek
Eigen
Menu: niet wachten
Geen verbinding met
Zet de koppelstand aan en probeer opnieuw
%s vergeten?
Vergeten
Verbinding met %s verbreken om een ander apparaat te zoeken?
Zoeken
Verbreken
Verbreken lukte niet, probeer opnieuw
Opnieuw zoeken
Apparaten zoeken
Zet koppelstand aan
%d gevonden
Kies een apparaat
Niets gevonden
Verbreken
Verbinden
Ander apparaat zoeken
Apparaat vergeten
%s losgekoppeld
Diep
Bas
Stem
Helder
Hoog
Uit
Voller bij laag volume
Voller
Geluid
Wiel: stijl
Wiel: aanpassen
Wiel: Hz
banden
Midden: klaar
Midden: Hz
Standaardgeluid terugzetten?
Terugzetten
Nooit
%d min
Automatisch uit
iPair gaat uit na %d min zonder muziek.
iPair blijft aan zolang de iPod stroom geeft.
Midden: opslaan
Menu: annuleren
Opgeslagen
Model
Software
Speelt niet
Plugin
Info
Kleuren
Donker
Licht
Instellingen
Verbinden met iPair
Sluit je iPair aan
Een moment
Hij wordt vanzelf herkend.
Aangesloten
Update nodig
Werk de iPair bij met de iPair-app om het geluid hier in te stellen
Verbonden
Verbinding verbroken
iPair losgekoppeld
iPair aangesloten
""")

lang("pl", "polski", """
Twoje urządzenie
Odtwarzanie na
Połączono z
Łączenie z
Szukanie
Brak połączenia
Brak urządzenia
Nie
iPair jest zajęty, spróbuj za chwilę
Ten iPair wymaga aktualizacji
iPair nie odpowiada
Nie udało się, spróbuj ponownie
Oryginał
Więcej basu
Czysty wokal
Klasyka
Własny
Menu: nie czekaj
Nie można połączyć z
Włącz tryb parowania i spróbuj ponownie
Zapomnieć %s?
Zapomnij
Rozłączyć %s, aby znaleźć inne urządzenie?
Szukaj
Rozłączanie
Nie udało się rozłączyć, spróbuj ponownie
Szukaj ponownie
Szukaj urządzeń
Włącz tryb parowania
Znaleziono: %d
Wybierz urządzenie
Nic nie znaleziono
Rozłącz
Połącz
Szukaj innego
Zapomnij zapisane
Rozłączono %s
Dół
Bas
Głos
Jasne
Góra
Wył.
Pełniej przy cichym graniu
Pełniej
Dźwięk
Kółko: styl
Kółko: zmień
Kółko: Hz
pasma
Środek: gotowe
Środek: Hz
Przywrócić dźwięk domyślny?
Przywróć
Nigdy
%d min
Wyłączanie
iPair wyłączy się po %d min bez muzyki.
iPair działa, dopóki iPod go zasila.
Środek: zapisz
Menu: anuluj
Zapisano
Model
Program
Bez muzyki
Wtyczka
Informacje
Kolory
Ciemne
Jasne
Ustawienia
Łączenie z iPair
Podłącz iPair
Chwileczkę
Zostanie wykryty sam.
Podłączony
Aktualizuj
Zaktualizuj iPair w aplikacji iPair, aby ustawiać tu dźwięk
Połączono
Rozłączono
iPair odłączony
iPair podłączony
""")

lang("cs", "czech", """
Vaše zařízení
Hraje na
Připojeno k
Připojování k
Hledání
Nepřipojeno
Žádné zařízení
Ne
iPair je zaneprázdněn, zkuste to za chvíli
Tento iPair potřebuje aktualizaci
iPair neodpovídá
Nepovedlo se, zkuste to znovu
Původní
Více basů
Čistý zpěv
Klasika
Vlastní
Menu: nečekat
Nelze připojit k
Zapněte režim párování a zkuste to znovu
Zapomenout %s?
Zapomenout
Odpojit %s a hledat jiné zařízení?
Hledat
Odpojování
Nelze odpojit, zkuste to znovu
Hledat znovu
Hledat zařízení
Zapněte režim párování
Nalezeno: %d
Vyberte zařízení
Nic nenalezeno
Odpojit
Připojit
Hledat jiné
Zapomenout uložené
%s odpojeno
Sub
Basy
Hlas
Jasné
Výšky
Vyp.
Plnější při nízké hlasitosti
Plnější
Zvuk
Kolečko: styl
Kolečko: změna
Kolečko: Hz
pásma
Střed: hotovo
Střed: Hz
Obnovit výchozí zvuk?
Obnovit
Nikdy
%d min
Vypnutí
iPair se vypne po %d min bez hudby.
iPair zůstane zapnutý, dokud ho iPod napájí.
Střed: uložit
Menu: zrušit
Uloženo
Model
Software
Nehraje
Plugin
Informace
Barvy
Tmavé
Světlé
Nastavení
Připojování k iPair
Připojte iPair
Okamžik
Rozpozná se sám.
Připojen k iPodu
Aktualizovat
Aktualizujte iPair v aplikaci iPair, abyste zde nastavili zvuk
Připojeno
Odpojeno
iPair odpojen
iPair připojen
""")

lang("sv", "svenska", """
Din enhet
Spelar på
Ansluten till
Ansluter till
Söker
Inte ansluten
Ingen enhet än
Nej
iPair är upptagen, försök igen om en stund
Den här iPair behöver uppdateras
iPair svarar inte
Det gick inte, försök igen
Original
Mer bas
Tydlig röst
Klassiskt
Egen
Menu: sluta vänta
Kunde inte ansluta till
Slå på parkoppling och försök igen
Glöm %s?
Glöm
Koppla från %s för att söka en annan enhet?
Sök
Kopplar från
Kunde inte koppla från, försök igen
Sök igen
Sök enheter
Slå på parkoppling
%d hittade
Välj en att ansluta
Inget hittades
Koppla från
Anslut
Sök en annan enhet
Glöm sparad enhet
%s frånkopplad
Djup
Bas
Röst
Klar
Diskant
Av
Fylligare vid låg volym
Fylligare
Ljud
Hjul: stil
Hjul: ändra
Hjul: Hz
band
Mitten: klar
Mitten: Hz
Återställa ljudet?
Återställ
Aldrig
%d min
Stäng av
iPair stängs av efter %d min utan musik.
iPair är på så länge iPod ger ström.
Mitten: spara
Menu: avbryt
Sparat
Modell
Programvara
Spelar inte
Plugin
Om
Färger
Mörkt
Ljust
Inställningar
Ansluter till iPair
Anslut din iPair
Ett ögonblick
Den hittas av sig själv.
Inkopplad
Uppdatera
Uppdatera iPair med iPair-appen för att ställa in ljudet här
Ansluten
Frånkopplad
iPair urkopplad
iPair inkopplad
""")

lang("tr", "turkce", """
Cihazınız
Çalınan cihaz
Bağlı
Bağlanıyor
Aranıyor
Bağlı değil
Henüz cihaz yok
Hayır
iPair meşgul, birazdan yeniden deneyin
Bu iPair güncellenmeli
iPair yanıt vermiyor
Olmadı, yeniden deneyin
Orijinal
Daha çok bas
Net vokal
Klasik
Özel
Menu: bekleme
Bağlanılamadı
Eşleştirme modunu açıp yeniden deneyin
%s unutulsun mu?
Unut
Başka cihaz aramak için %s ayrılsın mı?
Ara
Ayrılıyor
Ayrılamadı, yeniden deneyin
Yeniden ara
Cihaz ara
Eşleştirme modunu açın
%d cihaz bulundu
Bağlanacak cihazı seçin
Cihaz bulunamadı
Bağlantıyı kes
Bağlan
Başka cihaz ara
Kayıtlı cihazı unut
%s ayrıldı
Derin
Bas
Ses
Parlak
Tiz
Kapalı
Kısık seste daha dolgun
Dolgun ses
Ses
Tekerlek: stil
Tekerlek: ayar
Tekerlek: Hz
bantlar
Orta: tamam
Orta: Hz
Ses varsayılana dönsün mü?
Sıfırla
Asla
%d dk
Oto. kapanma
iPair, müzik çalmazsa %d dk sonra kapanır.
iPod güç verdikçe iPair açık kalır.
Orta: kaydet
Menu: iptal
Kaydedildi
Model
Yazılım
Çalmıyor
Eklenti
Bilgi
Renkler
Koyu
Açık
Ayarlar
iPair'e bağlanıyor
iPair'i takın
Bir dakika
Kendiliğinden tanınır.
Takılı
Güncelleyin
Sesi buradan ayarlamak için iPair'i iPair uygulamasıyla güncelleyin
Bağlandı
Bağlantı kesildi
iPair çıkarıldı
iPair takıldı
""")

lang("ru", "russian", """
Ваше устройство
Играет на
Подключено к
Подключение к
Поиск
Нет подключения
Нет устройства
Нет
iPair занят, попробуйте чуть позже
Этому iPair нужно обновление
iPair не отвечает
Не получилось, попробуйте ещё раз
Исходный
Больше баса
Чёткий голос
Классика
Свой
Menu: не ждать
Не удалось подключить
Включите режим сопряжения и попробуйте ещё раз
Забыть %s?
Забыть
Отключить %s, чтобы найти другое устройство?
Искать
Отключение
Не удалось отключить, попробуйте ещё раз
Искать снова
Поиск устройств
Включите сопряжение
Найдено: %d
Выберите устройство
Ничего не найдено
Отключить
Подключить
Найти другое
Забыть устройство
%s отключено
Низ
Бас
Голос
Ярко
Верх
Выкл
Полнее на малой громкости
Полнее
Звук
Колесо: стиль
Колесо: менять
Колесо: Гц
полосы
Центр: готово
Центр: Гц
Вернуть исходный звук?
Вернуть
Никогда
%d мин
Автовыкл.
iPair выключится через %d мин без музыки.
iPair включён, пока iPod даёт питание.
Центр: сохранить
Menu: отмена
Сохранено
Модель
Прошивка
Не играет
Плагин
Сведения
Цвета
Тёмные
Светлые
Настройки
Подключение к iPair
Подключите iPair
Минуту
Он определится сам.
Подключён к iPod
Обновите
Обновите iPair в приложении iPair, чтобы настраивать звук здесь
Подключено
Отключено
iPair отсоединён
iPair подключён
""")

lang("uk", "ukrainian", """
Ваш пристрій
Грає на
Підключено до
Підключення до
Пошук
Не підключено
Немає пристрою
Ні
iPair зайнятий, спробуйте трохи згодом
Цей iPair потребує оновлення
iPair не відповідає
Не вдалося, спробуйте ще раз
Оригінал
Більше басу
Чіткий голос
Класика
Власний
Menu: не чекати
Не вдалося підключити
Увімкніть режим сполучення і спробуйте ще раз
Забути %s?
Забути
Відключити %s, щоб знайти інший пристрій?
Шукати
Відключення
Не вдалося відключити, спробуйте ще раз
Шукати знову
Пошук пристроїв
Увімкніть сполучення
Знайдено: %d
Виберіть пристрій
Нічого не знайдено
Відключити
Підключити
Знайти інший
Забути пристрій
%s відключено
Низ
Бас
Голос
Ясно
Верх
Вимк
Повніше на малій гучності
Повніше
Звук
Колесо: стиль
Колесо: змінити
Колесо: Гц
смуги
Центр: готово
Центр: Гц
Повернути початковий звук?
Повернути
Ніколи
%d хв
Автовимкнення
iPair вимкнеться через %d хв без музики.
iPair увімкнений, поки iPod дає живлення.
Центр: зберегти
Menu: скасувати
Збережено
Модель
Прошивка
Не грає
Плагін
Відомості
Кольори
Темні
Світлі
Налаштування
Підключення до iPair
Підключіть iPair
Хвилинку
Він визначиться сам.
Підключено до iPod
Оновіть
Оновіть iPair у застосунку iPair, щоб налаштовувати звук тут
Підключено
Відключено
iPair від'єднано
iPair під'єднано
""")

lang("ja", "japanese", """
お使いの機器
再生中
接続済み
接続中
検索中
未接続
機器なし
いいえ
iPairは処理中です。少し待ってからやり直してください
このiPairは更新が必要です
iPairが応答しません
できませんでした。もう一度お試しください
オリジナル
低音強調
クリア音声
クラシック
カスタム
Menu: 待たない
接続できません
ペアリングモードにして、もう一度お試しください
%sを削除しますか?
削除
%sを切断して別の機器を探しますか?
探す
切断中
切断できません。もう一度お試しください
もう一度探す
機器を探す
ペアリングをオンに
%d台見つかりました
接続する機器を選択
見つかりません
切断
接続
別の機器を探す
保存した機器を削除
%sを切断しました
重低音
低音
声
明瞭
高音
オフ
小音量でも豊かな音
豊かな音
サウンド
ホイール: スタイル
ホイール: 調整
ホイール: Hz
バンド
中央: 完了
中央: Hz
音を初期設定に戻しますか?
戻す
しない
%d分
自動オフ
音楽なしで%d分たつとiPairの電源が切れます。
iPodの給電中、iPairはオンのままです。
中央: 保存
Menu: 中止
保存しました
モデル
ソフトウェア
停止中
プラグイン
情報
配色
ダーク
ライト
設定
iPairに接続中
iPairを接続してください
お待ちください
自動で認識されます。
iPodに接続済み
要更新
ここで音を調整するには、iPairアプリでiPairを更新してください
接続しました
切断しました
iPairが外されました
iPairが接続されました
""")

lang("ko", "korean", """
내 기기
재생 중
연결됨
연결 중
검색 중
연결 안 됨
기기 없음
아니요
iPair가 사용 중입니다. 잠시 후 다시 시도하세요
이 iPair는 업데이트가 필요합니다
iPair가 응답하지 않습니다
실패했습니다. 다시 시도하세요
원음
저음 강조
선명한 보컬
클래식
사용자
Menu: 그만 기다리기
연결할 수 없음
페어링 모드를 켜고 다시 시도하세요
%s 삭제할까요?
삭제
%s 연결을 끊고 다른 기기를 찾을까요?
찾기
연결 끊는 중
연결을 끊지 못했습니다. 다시 시도하세요
다시 찾기
기기 찾기
페어링 모드를 켜세요
%d개 찾음
연결할 기기 선택
찾은 기기 없음
연결 끊기
연결
다른 기기 찾기
저장된 기기 삭제
%s 연결 끊김
초저음
저음
음성
밝게
고음
끔
작은 음량에서 풍부하게
풍부하게
소리
휠: 스타일
휠: 조절
휠: Hz
밴드
가운데: 완료
가운데: Hz
소리를 기본값으로 되돌릴까요?
되돌리기
안 함
%d분
자동 꺼짐
음악이 없으면 %d분 후 iPair가 꺼집니다.
iPod이 전원을 주는 동안 iPair는 켜져 있습니다.
가운데: 저장
Menu: 취소
저장됨
모델
소프트웨어
재생 안 함
플러그인
정보
색상
어둡게
밝게
설정
iPair에 연결 중
iPair를 꽂으세요
잠시만요
자동으로 인식됩니다.
iPod에 꽂힘
업데이트 필요
여기서 소리를 조절하려면 iPair 앱으로 iPair를 업데이트하세요
연결됨
연결 끊김
iPair 분리됨
iPair 연결됨
""")

lang("zh", "chinese-simp", """
你的设备
正在播放
已连接
正在连接
正在搜索
未连接
暂无设备
否
iPair 正忙，请稍后再试
此 iPair 需要更新软件
iPair 没有响应
没有成功，请再试一次
原声
增强低音
清晰人声
古典
自定义
Menu: 不再等待
无法连接
打开配对模式后再试一次
忘记 %s？
忘记
断开 %s 并查找其他设备？
查找
正在断开
无法断开，请再试一次
重新搜索
查找设备
请打开配对模式
找到 %d 个设备
选择要连接的设备
没有找到设备
断开连接
连接
查找其他设备
忘记已保存的设备
已断开 %s
超低
低音
人声
明亮
高音
关
小音量时更饱满
更饱满
声音
转盘: 风格
转盘: 调节
转盘: Hz
频段
中键: 完成
中键: Hz
恢复默认声音？
恢复
从不
%d 分钟
自动关机
%d 分钟没有音乐后 iPair 自动关机。
iPod 供电时 iPair 一直开机。
中键: 保存
Menu: 取消
已保存
型号
软件
未播放
插件
关于
颜色
深色
浅色
设置
正在连接 iPair
请插入 iPair
请稍候
会自动识别，无需按键。
已插入 iPod
需要更新
请用 iPair 应用更新 iPair，然后在这里调节声音
已连接
已断开连接
iPair 已拔出
iPair 已插入
""")

lang("tw", "chinese-trad", """
你的裝置
正在播放
已連線
正在連線
正在搜尋
未連線
尚無裝置
否
iPair 忙碌中，請稍後再試
此 iPair 需要更新軟體
iPair 沒有回應
沒有成功，請再試一次
原聲
加強低音
清晰人聲
古典
自訂
Menu: 不再等待
無法連線
開啟配對模式後再試一次
忘記 %s？
忘記
中斷 %s 並尋找其他裝置？
尋找
正在中斷
無法中斷，請再試一次
重新搜尋
尋找裝置
請開啟配對模式
找到 %d 個裝置
選擇要連線的裝置
找不到裝置
中斷連線
連線
尋找其他裝置
忘記已儲存的裝置
已中斷 %s
超低
低音
人聲
明亮
高音
關
小音量時更飽滿
更飽滿
聲音
轉盤: 風格
轉盤: 調整
轉盤: Hz
頻段
中鍵: 完成
中鍵: Hz
恢復預設聲音？
恢復
永不
%d 分鐘
自動關機
%d 分鐘沒有音樂後 iPair 自動關機。
iPod 供電時 iPair 會一直開機。
中鍵: 儲存
Menu: 取消
已儲存
型號
軟體
未播放
外掛
關於
顏色
深色
淺色
設定
正在連線 iPair
請插入 iPair
請稍候
會自動辨識，無需按鍵。
已插入 iPod
需要更新
請用 iPair 應用程式更新 iPair，再於此調整聲音
已連線
已中斷連線
iPair 已拔出
iPair 已插入
""")

GPL = """/***************************************************************************
 * %s
 *
 * Made by tools of the iPair plugin (mklang.py), do not edit.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This software is distributed on an "AS IS" basis, WITHOUT WARRANTY OF ANY
 * KIND, either express or implied.
 *
 ****************************************************************************/
"""

def c(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'

def main(src):
    n = len(IDS) + len(CORE)
    en = LANGS[0][2]
    import os
    for code, files, t in LANGS:
        if len(t) != n:
            sys.exit("%s: %d texts, not %d" % (code, len(t), n))
        for f in files:
            if not os.path.exists("%s/apps/lang/%s.lang" % (src, f)):
                sys.exit("no such language: " + f)
        for i, s in enumerate(t):
            if re.findall("%.", s) != re.findall("%.", en[i]):
                sys.exit("%s: %r does not match %r" % (code, s, en[i]))

    with open(src + "/apps/plugins/ipair_lang.h", "w", encoding="utf-8") as o:
        o.write(GPL % "Texts of the iPair plugin")
        o.write("enum {\n" + "".join("    S_%s,\n" % i for i in IDS)
                + "    S_COUNT\n};\n")
        for code, files, t in LANGS:
            o.write("\nstatic const char * const text_%s[S_COUNT] = {\n" % code)
            for i, s in zip(IDS, t):
                o.write("    [S_%s] = %s,\n" % (i, c(s)))
            o.write("};\n")
        o.write("\n/* The first one is for all other languages */\n"
                "static const struct {\n    const char *file;\n"
                "    const char * const *texts;\n} languages[] = {\n")
        for code, files, t in LANGS:
            for f in files:
                o.write('    { "%s", text_%s },\n' % (f, code))
        o.write("};\n")

    with open(src + "/apps/iap/iap-plab-lang.h", "w", encoding="utf-8") as o:
        o.write(GPL % "Messages about the iPair")
        o.write("enum {\n" + "".join("    MSG_%s,\n" % i for i in CORE)
                + "    MSG_COUNT\n};\n\n"
                "/* The first one is for all other languages */\n"
                "static const struct {\n    const char *file;\n"
                "    const char *text[MSG_COUNT];\n} messages[] = {\n")
        for code, files, t in LANGS:
            for f in files:
                o.write('    { "%s", {\n' % f)
                for s in t[len(IDS):]:
                    o.write("        %s,\n" % c(s))
                o.write("    } },\n")
        o.write("};\n")
    print(n, "texts,", len(LANGS), "languages")

main(sys.argv[1])
