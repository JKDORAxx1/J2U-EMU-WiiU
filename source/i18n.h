// Idiomas de la interfaz (Español / English).
// El texto del código está escrito en español y sirve de "clave": T("Jugar") devuelve "Jugar" en español y "Play" en inglés.
// Si una frase no está en la tabla (i18n.cpp) se muestra tal cual, así que nunca sale un texto vacío.
#pragma once
#include <string>

enum Lang { LANG_ES = 0, LANG_EN, LANG_COUNT };

void setLanguage(int lang);          // 0 = Español, 1 = English (cualquier otro valor se toma como español)
int language();
std::string T(const char *es);       // traduce una frase al idioma actual
inline std::string T(const std::string &es) { return T(es.c_str()); }
const char *languageName(int lang);  // nombre del idioma en su propio idioma: "Español", "English"
