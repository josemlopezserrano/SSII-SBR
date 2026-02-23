#include <iostream>
#include "lector.hpp"

using namespace std;

static string conectivaStr(Conectiva c) {
    switch (c) {
        case Conectiva::Y:       return "Y";
        case Conectiva::O:       return "O";
        case Conectiva::NINGUNA: return "-";
    }
    return "?";
}

static void imprimirBC(const BC& bc) {
    cout << "==============================" << endl;
    cout << " BASE DE CONOCIMIENTO" << endl;
    cout << " Numero de reglas: " << bc.reglas.size() << endl;
    cout << "==============================" << endl;

    for (const Regla& r : bc.reglas) {
        cout << "[" << r.id << "]" << endl;
        cout << "  Antecedente (" << conectivaStr(r.antecedente.conectiva) << "): ";
        for (size_t i = 0; i < r.antecedente.literales.size(); ++i) {
            if (i > 0) cout << " | ";
            cout << r.antecedente.literales[i];
        }
        cout << endl;
        cout << "  Consecuente: " << r.consecuente << endl;
        cout << "  FC: " << r.fc << endl;
        cout << endl;
    }
}

static void imprimirBH(const BH& bh) {
    cout << "==============================" << endl;
    cout << " BASE DE HECHOS" << endl;
    cout << " Numero de hechos: " << bh.hechos.size() << endl;
    cout << "==============================" << endl;

    for (const auto& par : bh.hechos)
        cout << "  " << par.first << "  ->  FC=" << par.second << endl;

    cout << endl;
    cout << "  Objetivo: " << bh.objetivo << endl;
    cout << endl;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        cerr << "Uso: " << argv[0] << " <fichero_BC> <fichero_BH>" << endl;
        return 1;
    }

    try {
        BC bc = parsearBC(argv[1]);
        BH bh = parsearBH(argv[2]);

        imprimirBC(bc);
        imprimirBH(bh);

    } catch (const exception& e) {
        cerr << "Error: " << e.what() << endl;
        return 1;
    }

    return 0;
}
