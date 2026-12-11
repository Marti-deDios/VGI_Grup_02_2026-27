#pragma once

#include <array>

// VGI_ESCACS_PERFILS_V4: radi constant, propietats individuals.
namespace EscacsFisica {
    struct Perfil { float massa, fregament, rebotBanda; };
    inline int tipus(int bola) {
        if (bola < 1 || bola == 8 || bola > 15) return -1;
        const int t = bola <= 7 ? bola - 1 : bola - 9;
        return t == 6 ? 0 : t;
    }
    inline Perfil perfil(int bola) {
        switch (tipus(bola)) {
        case 0: return { 0.140f, 0.62f, 0.74f }; // peo lleuger
        case 1: return { 0.170f, 0.43f, 0.74f }; // alfil mobil
        case 2: return { 0.260f, 0.62f, 0.74f }; // torre pesada
        case 3: return { 0.170f, 0.62f, 0.92f }; // cavall rebotador
        case 4: return { 0.170f, 0.62f, 0.74f }; // dama: premi de tirs
        case 5: return { 0.210f, 0.62f, 0.74f }; // rei
        default:return { 0.170f, 0.62f, 0.74f }; // blanca
        }
    }
    // Les dues primeres baixes del seu equip desactiven l'escut del rei.
    inline bool reiProtegit(int bola, const bool* actives) {
        if (bola != 6 && bola != 14) return false;
        const int inici = bola == 6 ? 1 : 9;
        int baixes = 0;
        for (int i = inici; i < inici + 7; ++i)
            if (i != bola && !actives[i]) ++baixes;
        return baixes < 2;
    }
}

class ReglesDosJugadors
{
public:
    enum class Resultat { Cap, Continua, CanviTorn, Falta, Victoria, Derrota, RepetirTrencada };
    enum class MotiuFalta { Cap, BlancaEmbocada, SenseContacte, ContacteIncorrecte, SenseBanda };

    void reinicia()
    {
        *this = ReglesDosJugadors();
    }

    void reiniciaEscacs() {
        reinicia(); escacs_ = true; grup_[0] = 1; grup_[1] = 2; trencada_ = false;
    }
    int puntsEscacs(int j) const { return punts_[j - 1]; }
    int bonusEscacs() const { return bonusEscacs_; }
    int pecaBonusEscacs() const { return pecaBonusEscacs_; }
    bool potTirar() const
    {
        return !enCurs_ && guanyador_ == 0;
    }

    bool iniciaTir()
    {
        if (!potTirar()) return false;
        enCurs_ = true;
        blancaEnMa_ = false;
        primerContacte_ = 0;
        primeraColor_ = 0;
        motiuUltimaFalta_ = MotiuFalta::Cap;
        bandaDespresContacte_ = false;
        embocadesTir_.fill(false);
        troneraNegraTir_ = -1;
        return true;
    }

    void registraContacte(int bola)
    {
        if (enCurs_ && primerContacte_ == 0 && bola >= 1 && bola <= 15)
            primerContacte_ = bola;
    }

    void registraBanda()
    {
        if (enCurs_ && primerContacte_ != 0)
            bandaDespresContacte_ = true;
    }

    void registraEmbocada(int bola, int tronera = -1)
    {
        if (!enCurs_ || bola < 0 || bola > 15 || embocadesTir_[bola]) return;
        embocadesTir_[bola] = true;
        if (!escacs_ && tronera >= 0 && tronera < 6) {
            const int grup = grupDeBola(bola);
            if (bola == 8) troneraNegraTir_ = tronera;
            else if (grup != 0) ultimaTroneraGrup_[grup - 1] = tronera;
        }
        if (bola > 0)
        {
            embocades_[bola] = true;
            if (grupDeBola(bola) != 0 && primeraColor_ == 0)
                primeraColor_ = bola;
        }
    }

    Resultat finalitzaTir()
    {
        if (!enCurs_) return Resultat::Cap;
        enCurs_ = false;
        if (escacs_) {
            // VGI_ESCACS_CAPTURA_REI: IDs coherents amb EscacsPeca (0..6).
            const int rival = 3 - jugador_;
            const int reiPropi = jugador_ == 1 ? 6 : 14;
            const int reiRival = rival == 1 ? 6 : 14;
            const bool contacteIncorrecte = primerContacte_ != 0 && !esDelGrup(primerContacte_, rival);
            const bool falta = embocadesTir_[0] || primerContacte_ == 0 || contacteIncorrecte;
            int captures = 0, bonus = 0;
            bool pecaPropia = false;
            bonusEscacs_ = 0; pecaBonusEscacs_ = -1;
            for (int b = 1; b <= 15; ++b) {
                if (!embocadesTir_[b]) continue;
                if (esDelGrup(b, jugador_)) pecaPropia = true;
                if (!esDelGrup(b, rival)) continue;
                const int tipus = b <= 7 ? b - 1 : b - 9;
                ++captures;
                bonus += tipus == 4 ? 3 : tipus == 2 ? 2 : 1;
                pecaBonusEscacs_ = tipus;
            }
            // El rei propi te prioritat (dos reis al mateix tir = derrota).
            // Capturar el rei rival amb falta o peca propia tambe es derrota.
            if (embocadesTir_[reiPropi] || (embocadesTir_[reiRival] && (falta || pecaPropia))) {
                guanyador_ = rival; return Resultat::Derrota;
            }
            if (embocadesTir_[reiRival]) {
                guanyador_ = jugador_; return Resultat::Victoria;
            }
            if (falta) {
                motiuUltimaFalta_ = embocadesTir_[0] ? MotiuFalta::BlancaEmbocada :
                    (primerContacte_ == 0 ? MotiuFalta::SenseContacte : MotiuFalta::ContacteIncorrecte);
                jugador_ = rival; blancaEnMa_ = true; tirsDisponibles_ = 2; return Resultat::Falta;
            }
            if (pecaPropia) {
                jugador_ = rival; tirsDisponibles_ = 1; return Resultat::CanviTorn;
            }
            punts_[jugador_ - 1] += captures;
            if (captures != 1) pecaBonusEscacs_ = -1;
            // Es consumeix el tir actual; les captures donen tirs nous.
            const int restants = tirsDisponibles_ - 1;
            const int total = restants + bonus;
            tirsDisponibles_ = total > 4 ? 4 : total;
            bonusEscacs_ = tirsDisponibles_ - restants;
            if (tirsDisponibles_ > 0) return Resultat::Continua;
            jugador_ = rival; tirsDisponibles_ = 1; return Resultat::CanviTorn;
        }
        const int jugadorAbans = jugador_;
        const int grupActual = grup_[jugadorAbans - 1];
        const int restantsAbans = comptaRestants(grupActual) + comptaEmbocadesAquestTir(grupActual);
        bool hiHaEmbocades = false;
        for (int bola = 1; bola <= 15; ++bola)
            if (grupDeBola(bola) != 0 && embocadesTir_[bola]) hiHaEmbocades = true;

        if (trencada_ && embocadesTir_[8])
            return Resultat::RepetirTrencada;

        bool contacteIncorrecte = primerContacte_ == 0;
        if (grupActual == 0)
            contacteIncorrecte = contacteIncorrecte || primerContacte_ == 8;
        else if (restantsAbans == 0)
            contacteIncorrecte = contacteIncorrecte || primerContacte_ != 8;
        else
            contacteIncorrecte = contacteIncorrecte || !esDelGrup(primerContacte_, grupActual);

        const bool falta = embocadesTir_[0] || contacteIncorrecte || (!hiHaEmbocades && !embocadesTir_[8] && !bandaDespresContacte_);
        if (embocadesTir_[0]) motiuUltimaFalta_ = MotiuFalta::BlancaEmbocada;
        else if (primerContacte_ == 0) motiuUltimaFalta_ = MotiuFalta::SenseContacte;
        else if (contacteIncorrecte) motiuUltimaFalta_ = MotiuFalta::ContacteIncorrecte;
        else if (!hiHaEmbocades && !embocadesTir_[8] && !bandaDespresContacte_) motiuUltimaFalta_ = MotiuFalta::SenseBanda;

        if (embocadesTir_[8])
        {
            const int objectiu = troneraFinalNegra(jugadorAbans);
            const bool victoriaLegal = !falta && !trencada_ && grupActual != 0 && restantsAbans == 0 &&
                objectiu >= 0 && troneraNegraTir_ == objectiu;
            guanyador_ = victoriaLegal ? jugadorAbans : 3 - jugadorAbans;
            return victoriaLegal ? Resultat::Victoria : Resultat::Derrota;
        }

        // Regla especial del saque inicial:
        // - Si solo entra un tipo de bola, se asigna al jugador que ha sacado.
        // - Si entran lisas y rayadas, la mesa sigue abierta y conserva el turno.
        // - Si el saque ha sido falta, no se asigna ningun grupo.
        if (trencada_ && !falta && grupActual == 0)
        {
            bool hiHaLlis = false;
            bool hiHaRatllades = false;
            for (int bola = 1; bola <= 15; ++bola)
            {
                if (!embocadesTir_[bola] || bola == 8) continue;
                if (bola >= 1 && bola <= 7) hiHaLlis = true;
                else if (bola >= 9 && bola <= 15) hiHaRatllades = true;
            }

            // Només una de les dues banderes activa implica assignar grup.
            if (hiHaLlis != hiHaRatllades)
            {
                const int assignat = hiHaLlis ? 1 : 2;
                grup_[jugadorAbans - 1] = assignat;
                grup_[2 - jugadorAbans] = 3 - assignat;
            }
        }

        // Assignacio normal en tirs posteriors al saque.
        if (!trencada_ && !falta && grupActual == 0 && primeraColor_ != 0)
        {
            const int assignat = grupDeBola(primeraColor_);
            grup_[jugadorAbans - 1] = assignat;
            grup_[2 - jugadorAbans] = 3 - assignat;
        }

        trencada_ = false;
        if (falta)
        {
            jugador_ = 3 - jugador_;
            blancaEnMa_ = embocadesTir_[0];
            tirsDisponibles_ = 2;
            return Resultat::Falta;
        }

        const int grupDespres = grup_[jugadorAbans - 1];
        bool embocadaValida = false;
        if (grupDespres == 0)
            embocadaValida = hiHaEmbocades;
        else
            for (int bola = 1; bola <= 15; ++bola)
                if (embocadesTir_[bola] && esDelGrup(bola, grupDespres)) embocadaValida = true;

        if (embocadaValida)
            return Resultat::Continua;

        if (tirsDisponibles_ > 1)
        {
            --tirsDisponibles_;
            return Resultat::Continua;
        }

        jugador_ = 3 - jugador_;
        tirsDisponibles_ = 1;
        return Resultat::CanviTorn;
    }

    int jugadorActual() const { return jugador_; }
    int tirsDisponibles() const { return tirsDisponibles_; }
    MotiuFalta motiuUltimaFalta() const { return motiuUltimaFalta_; }
    int guanyador() const { return guanyador_; }
    int grupJugador(int jugador) const { return jugador >= 1 && jugador <= 2 ? grup_[jugador - 1] : 0; }
    bool blancaEnMa() const { return blancaEnMa_; }
    void confirmaBlanca() { if (!enCurs_) blancaEnMa_ = false; }
    static int grupDeBola(int bola) {
        return bola >= 1 && bola <= 7 ? 1 : (bola >= 9 && bola <= 15 ? 2 : 0);
    }
    int troneraFinalNegra(int jugador) const {
        if (escacs_ || jugador < 1 || jugador > 2) return -1;
        const int grup = grupJugador(jugador);
        if (grup == 0 || comptaRestants(grup) != 0) return -1;
        // 0,1,2: +Y; 3,4,5: -Y. Diagonal for corners; fixed opposite corner for side pockets.
        static const int oposada[6] = {5, 3, 3, 2, 2, 0};
        const int ultima = ultimaTroneraGrup_[grup - 1];
        return ultima >= 0 && ultima < 6 ? oposada[ultima] : -1;
    }
    bool tirEnCurs() const { return enCurs_; }
    bool esTrencada() const { return trencada_; }

    int bolesRestants(int jugador) const
    {
        return comptaRestants(grupJugador(jugador));
    }

private:
    bool esDelGrup(int bola, int grup) const
    {
        return grup != 0 && grupDeBola(bola) == grup;
    }

    int comptaRestants(int grup) const
    {
        if (grup == 0) return 7;
        int restants = 0;
        for (int bola = 1; bola <= 15; ++bola)
            if (esDelGrup(bola, grup) && !embocades_[bola]) ++restants;
        return restants;
    }

    int comptaEmbocadesAquestTir(int grup) const
    {
        if (grup == 0) return 0;
        int compte = 0;
        for (int bola = 1; bola <= 15; ++bola)
            if (esDelGrup(bola, grup) && embocadesTir_[bola]) ++compte;
        return compte;
    }

    bool escacs_ = false;
    int punts_[2] = {};
    int bonusEscacs_ = 0, pecaBonusEscacs_ = -1;
    int jugador_ = 1;
    int tirsDisponibles_ = 1;
    MotiuFalta motiuUltimaFalta_ = MotiuFalta::Cap;
    int guanyador_ = 0;
    int grup_[2] = { 0, 0 };
    bool trencada_ = true;
    bool enCurs_ = false;
    bool blancaEnMa_ = false;
    int primerContacte_ = 0;
    int primeraColor_ = 0;
    int ultimaTroneraGrup_[2] = {-1, -1};
    int troneraNegraTir_ = -1;
    bool bandaDespresContacte_ = false;
    std::array<bool, 16> embocades_{};
    std::array<bool, 16> embocadesTir_{};
};
