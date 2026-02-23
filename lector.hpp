#ifndef LECTOR_HPP
#define LECTOR_HPP

#include <string>
#include <vector>
#include <map>

// ============================================================
// TIPOS Y ESTRUCTURAS
// ============================================================

enum class Conectiva {
    NINGUNA,
    Y,
    O
};

struct Antecedente {
    std::vector<std::string> literales;
    Conectiva conectiva = Conectiva::NINGUNA;
};

struct Regla {
    std::string   id;           // e.g. "R1"
    Antecedente   antecedente;
    std::string   consecuente;
    double        fc;
};

struct BC {
    std::vector<Regla> reglas;
};

struct BH {
    std::map<std::string, double> hechos;  // nombre (minúsculas) → FC
    std::string objetivo;
};

// ============================================================
// INTERFAZ PÚBLICA
// ============================================================

// Parsea el fichero de Base de Conocimiento y devuelve la BC.
// Lanza std::runtime_error si el fichero no existe o tiene formato incorrecto.
BC parsearBC(const std::string& rutaFichero);

// Parsea el fichero de Base de Hechos y devuelve la BH.
// Lanza std::runtime_error si el fichero no existe o tiene formato incorrecto.
BH parsearBH(const std::string& rutaFichero);

#endif // LECTOR_HPP
