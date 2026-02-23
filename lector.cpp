#include "lector.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <algorithm>

using namespace std;

// ============================================================
// HELPERS (privados, solo visibles en este fichero)
// ============================================================

static string toLower(const string& s) {
    string r = s;
    transform(r.begin(), r.end(), r.begin(), ::tolower);
    return r;
}

static string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

// Extrae el valor de "FC=<val>", elimina ", FC=<val>" de la línea
// y devuelve el valor como double.
// Modifica 'linea' in-place.
static double parsearFC(string& linea) {
    string lLow = toLower(linea);
    size_t pos = lLow.find("fc=");
    if (pos == string::npos)
        throw runtime_error("No se encontro 'FC=' en: " + linea);

    string valorStr = trim(linea.substr(pos + 3));
    double valor;
    try {
        valor = stod(valorStr);
    } catch (...) {
        throw runtime_error("Valor de FC invalido: '" + valorStr + "'");
    }
    if (valor < -1.0 || valor > 1.0)
        throw runtime_error("FC fuera de rango [-1,1]: " + to_string(valor));

    // Eliminar "FC=..." y la coma/espacio previo que lo separa
    string antes = linea.substr(0, pos);
    size_t last = antes.find_last_not_of(", \t");
    linea = (last == string::npos) ? "" : antes.substr(0, last + 1);

    return valor;
}

// Parsea el texto del antecedente de una regla.
// Ejemplos: "h2 o h3", "h5 y h6", "h4"
static Antecedente parsearAntecedente(const string& texto) {
    Antecedente ant;

    istringstream iss(texto);
    vector<string> tokens;
    string tok;
    while (iss >> tok) tokens.push_back(tok);

    if (tokens.empty())
        throw runtime_error("Antecedente vacio");

    // Detectar conectiva buscando "y" u "o" entre los tokens
    Conectiva conectiva = Conectiva::NINGUNA;
    for (size_t i = 1; i < tokens.size(); ++i) {
        string tLow = toLower(tokens[i]);
        if (tLow == "y") {
            if (conectiva == Conectiva::O)
                throw runtime_error("Mezcla de Y y O no soportada: " + texto);
            conectiva = Conectiva::Y;
        } else if (tLow == "o") {
            if (conectiva == Conectiva::Y)
                throw runtime_error("Mezcla de Y y O no soportada: " + texto);
            conectiva = Conectiva::O;
        }
    }
    ant.conectiva = conectiva;

    // Recoger los literales (tokens que no son "y" ni "o")
    for (const string& t : tokens) {
        string tLow = toLower(t);
        if (tLow != "y" && tLow != "o")
            ant.literales.push_back(tLow);
    }

    if (ant.literales.empty())
        throw runtime_error("No se encontraron literales en el antecedente: " + texto);

    return ant;
}

// Parsea una línea de regla completa.
// Formato: "Ri: Si <antecedente> Entonces <consecuente>, FC=<valor>"
static Regla parsearLineaRegla(const string& lineaOriginal) {
    Regla regla;
    string linea = lineaOriginal;

    // 1. Extraer FC (linea queda sin "FC=...")
    regla.fc = parsearFC(linea);

    // 2. Extraer identificador (antes de ":")
    size_t posDos = linea.find(':');
    if (posDos == string::npos)
        throw runtime_error("Falta ':' en la regla: " + lineaOriginal);
    regla.id = trim(linea.substr(0, posDos));
    linea    = trim(linea.substr(posDos + 1));

    // 3. Quitar "Si" inicial (case insensitive)
    string lLow = toLower(linea);
    if (lLow.substr(0, 2) != "si")
        throw runtime_error("Se esperaba 'Si' tras el identificador en: " + lineaOriginal);
    linea = trim(linea.substr(2));
    lLow  = toLower(linea);

    // 4. Buscar "Entonces"
    size_t posEnt = lLow.find("entonces");
    if (posEnt == string::npos)
        throw runtime_error("Falta 'Entonces' en la regla: " + lineaOriginal);

    string textoAnt  = trim(linea.substr(0, posEnt));
    string textoCons = trim(linea.substr(posEnt + 8)); // len("entonces") = 8

    // 5. Parsear antecedente y consecuente
    regla.antecedente = parsearAntecedente(textoAnt);
    regla.consecuente = toLower(textoCons);

    if (regla.consecuente.empty())
        throw runtime_error("Consecuente vacio en la regla: " + lineaOriginal);

    return regla;
}

// ============================================================
// IMPLEMENTACIÓN PÚBLICA
// ============================================================

BC parsearBC(const string& rutaFichero) {
    BC bc;
    ifstream f(rutaFichero);
    if (!f.is_open())
        throw runtime_error("No se pudo abrir el fichero BC: " + rutaFichero);

    string linea;

    // Primera línea: número de reglas
    if (!getline(f, linea))
        throw runtime_error("Fichero BC vacio: " + rutaFichero);
    int nReglas;
    try {
        nReglas = stoi(trim(linea));
    } catch (...) {
        throw runtime_error("Primera linea del BC debe ser el numero de reglas, se leyo: '" + linea + "'");
    }

    // Leer cada regla (saltando líneas en blanco)
    for (int i = 0; i < nReglas; ++i) {
        do {
            if (!getline(f, linea))
                throw runtime_error("Fin de fichero BC inesperado (se esperaban " +
                                    to_string(nReglas) + " reglas)");
        } while (trim(linea).empty());

        bc.reglas.push_back(parsearLineaRegla(trim(linea)));
    }

    return bc;
}

BH parsearBH(const string& rutaFichero) {
    BH bh;
    ifstream f(rutaFichero);
    if (!f.is_open())
        throw runtime_error("No se pudo abrir el fichero BH: " + rutaFichero);

    string linea;

    // Primera línea: número de hechos
    if (!getline(f, linea))
        throw runtime_error("Fichero BH vacio: " + rutaFichero);
    int nHechos;
    try {
        nHechos = stoi(trim(linea));
    } catch (...) {
        throw runtime_error("Primera linea del BH debe ser el numero de hechos, se leyo: '" + linea + "'");
    }

    // Leer cada hecho (saltando líneas en blanco)
    for (int i = 0; i < nHechos; ++i) {
        do {
            if (!getline(f, linea))
                throw runtime_error("Fin de fichero BH inesperado (se esperaban " +
                                    to_string(nHechos) + " hechos)");
        } while (trim(linea).empty());

        string lineaTrim = trim(linea);
        double fc = 1.0;

        if (toLower(lineaTrim).find("fc=") != string::npos)
            fc = parsearFC(lineaTrim);  // lineaTrim queda solo con el nombre

        bh.hechos[toLower(trim(lineaTrim))] = fc;
    }

    // Buscar la palabra "Objetivo"
    bool encontrado = false;
    while (getline(f, linea)) {
        if (toLower(trim(linea)) == "objetivo") {
            encontrado = true;
            break;
        }
    }
    if (!encontrado)
        throw runtime_error("No se encontro 'Objetivo' en el fichero BH");

    // Siguiente línea no vacía: el hecho objetivo
    while (getline(f, linea)) {
        string t = trim(linea);
        if (!t.empty()) {
            bh.objetivo = toLower(t);
            break;
        }
    }
    if (bh.objetivo.empty())
        throw runtime_error("No se encontro el hecho objetivo tras 'Objetivo'");

    return bh;
}
