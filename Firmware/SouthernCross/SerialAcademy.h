#pragma once
#include <stdint.h>
#include <stddef.h>

// All commands run through the actual ROM interpreter. No simulated answers.
enum class SerialCheck { Command, Hex, Exit, Reject, Toggle, Transport };
struct SerialStep {
    const char *input, *hint, *output;
    uint16_t address;
    uint8_t value;
    SerialCheck kind;
    bool prompt;
};
struct SerialLesson { const char *title; unsigned count; SerialStep steps[5]; };
static constexpr SerialLesson serialLessons[] = {
    {"Aide H", 1, {
        {"H", "Afficher les sept commandes", "Download INTEL Hex", 0x0000, 0x00, SerialCheck::Command, true},
    }},
    {"Lire la ROM", 2, {
        {"D0000\r", "Lire 16 octets; ESC pour sortir", "0000", 0x0000, 0x00, SerialCheck::Command, false},
        {"\033", "Quitter le dump / la saisie", ">", 0x0000, 0x00, SerialCheck::Command, true},
    }},
    {"Parcourir la RAM", 3, {
        {"D2110\r", "Lire 16 octets; ESC pour sortir", "2110", 0x0000, 0x00, SerialCheck::Command, false},
        {" ", "SPACE : bloc suivant", "2120", 0x0000, 0x00, SerialCheck::Command, false},
        {"\033", "Quitter le dump / la saisie", ">", 0x0000, 0x00, SerialCheck::Command, true},
    }},
    {"Annuler une adresse", 1, {
        {"D21\033", "ESC annule une adresse incomplete", ">", 0x0000, 0x00, SerialCheck::Command, true},
    }},
    {"Quitter le moniteur", 1, {
        {"X", "Retour au clavier historique", "Bye", 0x0000, 0x00, SerialCheck::Exit, false},
    }},
    {"Ecrire A5", 3, {
        {"M2110A5\033", "Ecrire puis quitter avec ESC", ">", 0x2110, 0xA5, SerialCheck::Command, true},
        {"D2110\r", "Lire 16 octets; ESC pour sortir", "2110 A5", 0x2110, 0xA5, SerialCheck::Command, false},
        {"\033", "Quitter le dump / la saisie", ">", 0x0000, 0x00, SerialCheck::Command, true},
    }},
    {"Ecrire trois octets", 5, {
        {"M2110123456\033", "Ecrire puis quitter avec ESC", ">", 0x2110, 0x12, SerialCheck::Command, true},
        {"D2110\r", "Lire 16 octets; ESC pour sortir", "2110 12", 0x2110, 0x12, SerialCheck::Command, false},
        {"\033", "Quitter le dump / la saisie", ">", 0x0000, 0x00, SerialCheck::Command, true},
        {"D2112\r", "Lire 16 octets; ESC pour sortir", "2112 56", 0x2112, 0x56, SerialCheck::Command, false},
        {"\033", "Quitter le dump / la saisie", ">", 0x0000, 0x00, SerialCheck::Command, true},
    }},
    {"Texte ASCII HI", 5, {
        {"M21104849\033", "Ecrire puis quitter avec ESC", ">", 0x2110, 0x48, SerialCheck::Command, true},
        {"D2110\r", "Lire 16 octets; ESC pour sortir", "2110 48", 0x2110, 0x48, SerialCheck::Command, false},
        {"\033", "Quitter le dump / la saisie", ">", 0x0000, 0x00, SerialCheck::Command, true},
        {"D2111\r", "Lire 16 octets; ESC pour sortir", "2111 49", 0x2111, 0x49, SerialCheck::Command, false},
        {"\033", "Quitter le dump / la saisie", ">", 0x0000, 0x00, SerialCheck::Command, true},
    }},
    {"Modifier une valeur", 4, {
        {"M21103C\033", "Ecrire puis quitter avec ESC", ">", 0x2110, 0x3C, SerialCheck::Command, true},
        {"M21107E\033", "Ecrire puis quitter avec ESC", ">", 0x2110, 0x7E, SerialCheck::Command, true},
        {"D2110\r", "Lire 16 octets; ESC pour sortir", "2110 7E", 0x2110, 0x7E, SerialCheck::Command, false},
        {"\033", "Quitter le dump / la saisie", ">", 0x0000, 0x00, SerialCheck::Command, true},
    }},
    {"ROM protegee", 3, {
        {"M000000\033", "Tentative ecriture ROM : refus", "?", 0x0000, 0x00, SerialCheck::Command, true},
        {"D0000\r", "Lire 16 octets; ESC pour sortir", "0000", 0x0000, 0x00, SerialCheck::Command, false},
        {"\033", "Quitter le dump / la saisie", ">", 0x0000, 0x00, SerialCheck::Command, true},
    }},
    {"Addition 5 + 7", 4, {
        {":082100003E05C607321021C99B\n:00000001FF\n", "I + fichier Intel HEX valide", "File Received OK", 0x2100, 0x3E, SerialCheck::Hex, true},
        {"G2100\r", "Executer le programme (RET)", ">", 0x2110, 0x0C, SerialCheck::Command, true},
        {"D2110\r", "Lire 16 octets; ESC pour sortir", "2110 0C", 0x2110, 0x0C, SerialCheck::Command, false},
        {"\033", "Quitter le dump / la saisie", ">", 0x0000, 0x00, SerialCheck::Command, true},
    }},
    {"Soustraction 9 - 4", 4, {
        {":082100003E09D604321021C98A\n:00000001FF\n", "I + fichier Intel HEX valide", "File Received OK", 0x2100, 0x3E, SerialCheck::Hex, true},
        {"G2100\r", "Executer le programme (RET)", ">", 0x2110, 0x05, SerialCheck::Command, true},
        {"D2110\r", "Lire 16 octets; ESC pour sortir", "2110 05", 0x2110, 0x05, SerialCheck::Command, false},
        {"\033", "Quitter le dump / la saisie", ">", 0x0000, 0x00, SerialCheck::Command, true},
    }},
    {"Multiplication 3 x 4", 4, {
        {":0B2100000604AFC60310FC321021C91A\n:00000001FF\n", "I + fichier Intel HEX valide", "File Received OK", 0x2100, 0x06, SerialCheck::Hex, true},
        {"G2100\r", "Executer le programme (RET)", ">", 0x2110, 0x0C, SerialCheck::Command, true},
        {"D2110\r", "Lire 16 octets; ESC pour sortir", "2110 0C", 0x2110, 0x0C, SerialCheck::Command, false},
        {"\033", "Quitter le dump / la saisie", ">", 0x0000, 0x00, SerialCheck::Command, true},
    }},
    {"Boucle DJNZ", 4, {
        {":0A2100000605AF3C10FD321021C9A6\n:00000001FF\n", "I + fichier Intel HEX valide", "File Received OK", 0x2100, 0x06, SerialCheck::Hex, true},
        {"G2100\r", "Executer le programme (RET)", ">", 0x2110, 0x05, SerialCheck::Command, true},
        {"D2110\r", "Lire 16 octets; ESC pour sortir", "2110 05", 0x2110, 0x05, SerialCheck::Command, false},
        {"\033", "Quitter le dump / la saisie", ">", 0x0000, 0x00, SerialCheck::Command, true},
    }},
    {"Masque AND", 4, {
        {":082100003EABE60F321021C9CD\n:00000001FF\n", "I + fichier Intel HEX valide", "File Received OK", 0x2100, 0x3E, SerialCheck::Hex, true},
        {"G2100\r", "Executer le programme (RET)", ">", 0x2110, 0x0B, SerialCheck::Command, true},
        {"D2110\r", "Lire 16 octets; ESC pour sortir", "2110 0B", 0x2110, 0x0B, SerialCheck::Command, false},
        {"\033", "Quitter le dump / la saisie", ">", 0x0000, 0x00, SerialCheck::Command, true},
    }},
    {"Retenue C", 4, {
        {":0C2100003EFFC6013E00CE00321021C997\n:00000001FF\n", "I + fichier Intel HEX valide", "File Received OK", 0x2100, 0x3E, SerialCheck::Hex, true},
        {"G2100\r", "Executer le programme (RET)", ">", 0x2110, 0x01, SerialCheck::Command, true},
        {"D2110\r", "Lire 16 octets; ESC pour sortir", "2110 01", 0x2110, 0x01, SerialCheck::Command, false},
        {"\033", "Quitter le dump / la saisie", ">", 0x0000, 0x00, SerialCheck::Command, true},
    }},
    {"Zero : saut JR Z", 4, {
        {":0A210000AF28023EFF3C321021C957\n:00000001FF\n", "I + fichier Intel HEX valide", "File Received OK", 0x2100, 0xAF, SerialCheck::Hex, true},
        {"G2100\r", "Executer le programme (RET)", ">", 0x2110, 0x01, SerialCheck::Command, true},
        {"D2110\r", "Lire 16 octets; ESC pour sortir", "2110 01", 0x2110, 0x01, SerialCheck::Command, false},
        {"\033", "Quitter le dump / la saisie", ">", 0x0000, 0x00, SerialCheck::Command, true},
    }},
    {"Pile PUSH / POP", 4, {
        {":0A210000013412C5D17B321021C951\n:00000001FF\n", "I + fichier Intel HEX valide", "File Received OK", 0x2100, 0x01, SerialCheck::Hex, true},
        {"G2100\r", "Executer le programme (RET)", ">", 0x2110, 0x34, SerialCheck::Command, true},
        {"D2110\r", "Lire 16 octets; ESC pour sortir", "2110 34", 0x2110, 0x34, SerialCheck::Command, false},
        {"\033", "Quitter le dump / la saisie", ">", 0x0000, 0x00, SerialCheck::Command, true},
    }},
    {"Rotation RLCA", 4, {
        {":072100003E8107321021C9E6\n:00000001FF\n", "I + fichier Intel HEX valide", "File Received OK", 0x2100, 0x3E, SerialCheck::Hex, true},
        {"G2100\r", "Executer le programme (RET)", ">", 0x2110, 0x03, SerialCheck::Command, true},
        {"D2110\r", "Lire 16 octets; ESC pour sortir", "2110 03", 0x2110, 0x03, SerialCheck::Command, false},
        {"\033", "Quitter le dump / la saisie", ">", 0x0000, 0x00, SerialCheck::Command, true},
    }},
    {"Commande T / port 87", 1, {
        {"T", "Bascule demandee; latch non emule", "Single Step Toggle", 0x0000, 0x00, SerialCheck::Toggle, true},
    }},
    {"Intel HEX : transfert", 2, {
        {":062100003E42321021C92D\n:00000001FF\n", "I + fichier Intel HEX valide", "File Received OK", 0x2100, 0x3E, SerialCheck::Hex, true},
        {"G2100\r", "Executer le programme (RET)", ">", 0x2110, 0x42, SerialCheck::Command, true},
    }},
    {"Intel HEX : checksum", 2, {
        {":01210000429D\n:00000001FF\n", "Checksum invalide : refus local", "", 0x0000, 0x00, SerialCheck::Reject, true},
        {"H", "Le moniteur reste disponible", "Download INTEL Hex", 0x0000, 0x00, SerialCheck::Command, true},
    }},
    {"Emission ASCII", 2, {
        {":0B2100003E4FCD2B083E4BCD2B08C9F5\n:00000001FF\n", "I + fichier Intel HEX valide", "File Received OK", 0x2100, 0x3E, SerialCheck::Hex, true},
        {"G2100\r", "TXDATA : envoyer OK", "OK", 0x0000, 0x00, SerialCheck::Command, true},
    }},
    {"Reception ASCII", 4, {
        {":07210000CD5608321021C981\n:00000001FF\n", "I + fichier Intel HEX valide", "File Received OK", 0x2100, 0xCD, SerialCheck::Hex, true},
        {"G2100\rQ", "RXDATA : recevoir Q (51h)", ">", 0x2110, 0x51, SerialCheck::Command, true},
        {"D2110\r", "Lire 16 octets; ESC pour sortir", "2110 51", 0x2110, 0x51, SerialCheck::Command, false},
        {"\033", "Quitter le dump / la saisie", ">", 0x0000, 0x00, SerialCheck::Command, true},
    }},
    {"Comparer le transport", 1, {
        {"H", "Rejouer en serie originale puis ACIA", "Download INTEL Hex", 0x0000, 0x00, SerialCheck::Transport, true},
    }},
};
static constexpr unsigned serialLessonCount = sizeof(serialLessons)/sizeof(serialLessons[0]);

// SCNEO-specific lessons: use native commands, never classic ROM call addresses.
static constexpr SerialLesson neoLessons[] = {
    {"SCNEO : aide H", 1, {
        {"H", "Afficher les commandes natives / Native help", "Download INTEL Hex", 0, 0, SerialCheck::Command, true},
    }},
    {"SCNEO : lire la ROM", 2, {
        {"D0000\r", "Lire la ROM / Read ROM", "0000", 0, 0, SerialCheck::Command, false},
        {"\033", "ESC : retour / return", ">", 0, 0, SerialCheck::Command, true},
    }},
    {"SCNEO : modifier RAM", 3, {
        {"M2110A5\033", "Ecrire A5 / Write A5", ">", 0x2110, 0xA5, SerialCheck::Command, true},
        {"D2110\r", "Relire / Read back", "2110 A5", 0x2110, 0xA5, SerialCheck::Command, false},
        {"\033", "ESC : retour / return", ">", 0, 0, SerialCheck::Command, true},
    }},
    {"SCNEO : Intel HEX + GO", 2, {
        {":062100003E2A328021C9D5\n:00000001FF\n", "I : charger / Load Intel HEX", "File Received OK", 0x2100, 0x3E, SerialCheck::Hex, true},
        {"G2100\r", "GO : resultat / result 2180h = 2Ah", ">", 0x2180, 0x2A, SerialCheck::Command, true},
    }},
    {"SCNEO : checksum HEX", 2, {
        {":01210000429D\n:00000001FF\n", "Refus checksum / Reject checksum", "", 0, 0, SerialCheck::Reject, true},
        {"H", "Verifier le terminal / Check terminal", "Download INTEL Hex", 0, 0, SerialCheck::Command, true},
    }},
};
