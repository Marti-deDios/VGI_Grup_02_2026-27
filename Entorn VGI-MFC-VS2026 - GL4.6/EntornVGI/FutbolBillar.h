#pragma once
#include <cmath>
#include <random>
#include <Windows.h>
// VGI_FISICA_COMUNA: integracio amb desacceleracio constant, compartida amb billar.
namespace FisicaBillarComuna {
    struct PasRodament { float distancia, velocitatFinal; };
    inline PasRodament integra(float velocitat, float dt, float fre) {
        const float tAturada = velocitat / fre;
        const float t = dt < tAturada ? dt : tAturada;
        const float vf = velocitat - fre * dt;
        return { velocitat * t - 0.5f * fre * t * t, vf > 0.0f ? vf : 0.0f };
    }
}

// VGI_FUTBOL_EQUIPS_07: shared visual palette. No changes to physics.
namespace EquipacionsFutbol {
    enum { Num = 6 };
    struct Equip { const wchar_t* nom; float principal[4], accent[4], pantalons[4]; bool ratlles; };
    inline const Equip& obte(int id) {
        static const Equip equips[Num] = {
            { L"BLAU",    {0.055f,0.29f,0.84f,1}, {0.94f,0.95f,0.93f,1}, {0.025f,0.10f,0.28f,1}, false },
            { L"VERMELL", {0.83f,0.07f,0.12f,1}, {0.94f,0.95f,0.93f,1}, {0.32f,0.025f,0.045f,1}, false },
            { L"BAR\u00c7A",  {0.48f,0.035f,0.24f,1}, {0.045f,0.19f,0.64f,1}, {0.04f,0.09f,0.28f,1}, true },
            { L"MADRID",  {0.94f,0.94f,0.98f,1}, {0.17f,0.16f,0.32f,1}, {0.88f,0.88f,0.94f,1}, false },
            { L"BETIS",   {0.04f,0.58f,0.23f,1}, {0.95f,0.95f,0.95f,1}, {0.89f,0.91f,0.89f,1}, true },
            { L"DORTMUND",{0.98f,0.79f,0.055f,1}, {0.055f,0.055f,0.07f,1}, {0.055f,0.055f,0.07f,1}, false }
        };
        return equips[id >= 0 && id < Num ? id : 0];
    }
    inline int seguent(int actual, int altre, int pas) {
        do { actual = (actual + Num + pas) % Num; } while (actual == altre);
        return actual;
    }
}

// Football Billiards: independent rules and fixed-step simulation.
struct FutbolBillar {
    struct Vec { float x, y; };
    static constexpr float radi = 0.16f;
    static constexpr float limitX = 4.84f;
    static constexpr float limitY = 2.34f;
    static constexpr float porteria = 0.85f;
    Vec p[11]{}, v[11]{};
    int equipacio[2] = { 0, 1 };
    int gols[2]{}, torn = 1, seleccio = 1, guanyador = 0, camera = 1; // VGI_FUTBOL_CAMERA_V56
    float angle = 0, forca = 0, acumulador = 0, esperaGol = 0, temps = 0;
    // Rotació física de la pilota (quaternion)
    float rotX = 0.0f;
    float rotY = 0.0f;
    float rotZ = 0.0f;
    float rotW = 1.0f;

    bool moviment = false, carregant = false, bloqueig = true;
    // Estat anterior de les tecles de selecció (Q/E i fletxes).
    bool qAnt = true, eAnt = true, rAnt = true;
    bool ratoliCarrega = false;
    static constexpr float fregament = 1.05f;
    static constexpr float rebotBanda = 0.70f;
    static constexpr float rebotBoles = 0.84f;
    int ultimGol = 0;

    // La fitxa inicial es estable; el jugador pot triar qualsevol fitxa del seu equip.
    static int seleccioInicial(int jugador) { return jugador == 1 ? 1 : 6; }
    bool seleccionaFitxa(int index) {
        const int primera = seleccioInicial(torn);
        if (!disponible() || index < primera || index >= primera + 5) return false;
        seleccio = index;
        angle = std::atan2(p[0].y - p[index].y, p[0].x - p[index].x);
        return true;
    }

    // Select the nearest teammate to the football, preserving all manual controls.
    int fitxaMesPropera() const {
        const int primera = seleccioInicial(torn);
        int millor = primera;
        float distMillor = 1.0e30f;
        for (int i = primera; i < primera + 5; ++i) {
            const float dx = p[0].x - p[i].x, dy = p[0].y - p[i].y;
            const float dist = dx * dx + dy * dy;
            if (dist < distMillor) { distMillor = dist; millor = i; }
        }
        return millor;
    }
    static float llarg(Vec a) { return std::sqrt(a.x * a.x + a.y * a.y); }
    bool disponible() const { return !moviment && !carregant && esperaGol <= 0 && guanyador == 0; }
    void formacio() {
        p[0] = { 0,0 };
        rotX = 0.0f;
        rotY = 0.0f;
        rotZ = 0.0f;
        rotW = 1.0f;
        const Vec pos[5] = { {-3.95f,0},{-2.65f,-1.35f},{-2.65f,1.35f},{-0.95f,-0.7f},{-0.95f,0.7f} };
        for (int i = 0; i < 5; ++i) { p[i + 1] = pos[i]; p[i + 6] = { -pos[i].x,-pos[i].y }; }
        for (auto& b : v)b = { 0,0 };
        moviment = false; carregant = false; ratoliCarrega = false; forca = 0; acumulador = 0; bloqueig = true;
        seleccio = fitxaMesPropera();
        angle = std::atan2(p[0].y - p[seleccio].y, p[0].x - p[seleccio].x);
    }
    void reinicia() {
        const int e1 = equipacio[0], e2 = equipacio[1];
        *this = FutbolBillar();
        equipacio[0] = e1; equipacio[1] = e2;
        formacio();
    }
    void pausa() { carregant = false; ratoliCarrega = false; forca = 0; bloqueig = true; qAnt = eAnt = rAnt = true; }
    bool comencaRatoli() {
        if (!disponible())return false;
        carregant = true; ratoliCarrega = true; forca = 0; return true;
    }
    void forcaRatoli(float fraccio) {
        if (ratoliCarrega && carregant)forca = fraccio < 0 ? 0 : (fraccio > 1 ? 1 : fraccio);
    }
    int dispara() {
        carregant = false; ratoliCarrega = false;
        if (forca < 0.025f) { forca = 0; return 0; }
        moviment = true; acumulador = 0;
        const float velocitat = 1.15f + 6.65f * forca;
        v[seleccio] = { std::cos(angle) * velocitat,std::sin(angle) * velocitat };
        return 8;
    }
    int acabaRatoli() { return ratoliCarrega && carregant ? dispara() : 0; }
    void selecciona(int dir) {
        if (!disponible())return;
        int inici = torn == 1 ? 1 : 6;
        seleccio = inici + (seleccio - inici + dir + 5) % 5;
        angle = std::atan2(p[0].y - p[seleccio].y, p[0].x - p[seleccio].x);
    }
    void canviaTorn() {
        torn = 3 - torn;
        seleccio = fitxaMesPropera();
        angle = std::atan2(p[0].y - p[seleccio].y, p[0].x - p[seleccio].x);
        forca = 0;
    }
    void marca(int equip) {
        ++gols[equip - 1]; ultimGol = equip; esperaGol = 3.2f;
        for (auto& b : v)b = { 0,0 };
        moviment = false; carregant = false; ratoliCarrega = false; forca = 0; bloqueig = true;
        if (gols[equip - 1] >= 5)guanyador = equip;
        torn = 3 - equip;
    }
    // Returns a bit mask: 1 ball contact, 2 wall, 4 goal, 8 shot.
    int pas(float dt) {
        int so = 0;
        for (int i = 0; i < 11; ++i) {
            float speed = llarg(v[i]);
            if (speed > 0) {
                const auto pas = FisicaBillarComuna::integra(
                    speed, dt, fregament);

                // Desplaçament real de la pilota
                const float ux = v[i].x / speed;
                const float uy = v[i].y / speed;

                p[i].x += ux * pas.distancia;
                p[i].y += uy * pas.distancia;

                // Rotació física: distància recorreguda / radi
                if (i == 0 && pas.distancia > 0.0f) {
                    const float migAngle = pas.distancia / radi * 0.5f;

                    const float dx = -uy * std::sin(migAngle);
                    const float dy = ux * std::sin(migAngle);
                    const float dw = std::cos(migAngle);

                    const float x = dw * rotX + dx * rotW + dy * rotZ;
                    const float y = dw * rotY - dx * rotZ + dy * rotW;
                    const float z = dw * rotZ + dx * rotY - dy * rotX;
                    const float w = dw * rotW - dx * rotX - dy * rotY;

                    const float norma = std::sqrt(x * x + y * y + z * z + w * w);
                    if (norma > 0.000001f) {
                        rotX = x / norma;
                        rotY = y / norma;
                        rotZ = z / norma;
                        rotW = w / norma;
                    }
                }

                float nou = pas.velocitatFinal;
                v[i].x *= nou / speed; v[i].y *= nou / speed;
            }
            // Only the football can cross a goal mouth. Team balls rebound.
            if (i == 0 && std::fabs(p[i].y) < porteria - radi && std::fabs(p[i].x) >= limitX) { marca(p[i].x > 0 ? 1 : 2); return so | 4; }
            float lx = limitX - radi, ly = limitY - radi;
            bool boca = i == 0 && std::fabs(p[i].y) < porteria - radi;
            if (!boca && std::fabs(p[i].x) > lx) { float s = p[i].x > 0 ? 1.f : -1.f; p[i].x = s * lx; if (v[i].x * s > 0) { v[i].x *= -rebotBanda; so |= 2; } }
            if (std::fabs(p[i].y) > ly) { float s = p[i].y > 0 ? 1.f : -1.f; p[i].y = s * ly; if (v[i].y * s > 0) { v[i].y *= -rebotBanda; so |= 2; } }
        }
        // Equal-mass sphere impulses with positional correction.
        for (int sweep = 0; sweep < 3; ++sweep)for (int i = 0; i < 11; ++i)for (int j = i + 1; j < 11; ++j) {
            float dx = p[j].x - p[i].x, dy = p[j].y - p[i].y, d = std::sqrt(dx * dx + dy * dy);
            if (d >= 2 * radi)continue;
            float nx = d > 0.00001f ? dx / d : 1.f, ny = d > 0.00001f ? dy / d : 0.f;
            float corr = (2 * radi - d) * 0.5f;
            p[i].x -= nx * corr; p[i].y -= ny * corr; p[j].x += nx * corr; p[j].y += ny * corr;
            float rel = (v[j].x - v[i].x) * nx + (v[j].y - v[i].y) * ny;
            if (rel < 0) { float imp = -0.5f * (1.f + rebotBoles) * rel; v[i].x -= imp * nx; v[i].y -= imp * ny; v[j].x += imp * nx; v[j].y += imp * ny; if (imp > 0.10f)so |= 1; }
        }
        return so;
    }
    int actualitza(float dt, bool espai, bool esquerra, bool dreta, bool q, bool e, bool r) {
        int so = 0; temps += dt;

        // Les fletxes canvien de jugador només una vegada per pulsació.
        // Es mantenen també Q/E com a controls alternatius.
        const bool amunt = (GetAsyncKeyState(VK_UP) & 0x8000) != 0;
        const bool avall = (GetAsyncKeyState(VK_DOWN) & 0x8000) != 0;
        const bool seleccionarAnterior = q || amunt;
        const bool seleccionarSeguent = e || avall;

        if (r && !rAnt) { reinicia(); rAnt = true; return 0; }rAnt = r;
        if (esperaGol > 0) {
            esperaGol -= dt;
            if (esperaGol <= 0 && !guanyador) { esperaGol = 0; formacio(); }
            qAnt = seleccionarAnterior;
            eAnt = seleccionarSeguent;
            bloqueig = espai;
            return 0;
        }
        if (guanyador)return 0;
        if (seleccionarAnterior && !qAnt)selecciona(-1);
        if (seleccionarSeguent && !eAnt)selecciona(1);
        qAnt = seleccionarAnterior;
        eAnt = seleccionarSeguent;
        if (!moviment && !ratoliCarrega) {
            if (esquerra)angle += 1.45f * dt;
            if (dreta)angle -= 1.45f * dt;
            if (espai && !bloqueig && !carregant) { carregant = true; forca = 0.12f; }
            if (espai && carregant) { forca += dt / 0.95f; if (forca > 1)forca = 1; }
            if (!espai && carregant)so |= dispara();
        }
        bloqueig = espai;
        if (moviment) {
            acumulador += dt; const float pasFix = 1.f / 300.f;
            while (acumulador >= pasFix && moviment) { acumulador -= pasFix; so |= pas(pasFix); }
            bool quiet = true; for (auto b : v)if (llarg(b) > 0.025f)quiet = false;
            if (quiet && moviment) { for (auto& b : v)b = { 0,0 }; moviment = false; canviaTorn(); }
        }
        return so;
    }
};

// Assist prediction: the selected player's path uses the current shot force;
// the football path starts at impact and uses an angle-limited display length.
// Both are simulated on copies, so the live match is never modified.
struct PrediccioFutbol {
    enum { MAX_MOSTRES = 31 };
    FutbolBillar::Vec fitxa[MAX_MOSTRES]{}, pilota[MAX_MOSTRES]{};
    int nFitxa = 0, nPilota = 0;
    float alineacioContacte = 0.0f;
    bool hiHaContacte = false;
};

inline PrediccioFutbol prediuFutbol(const FutbolBillar& estat)
{
    PrediccioFutbol r;
    if (estat.moviment || estat.esperaGol > 0 || estat.guanyador ||
        estat.seleccio < 1 || estat.seleccio > 10) return r;

    const int seleccionada = estat.seleccio;
    const float forcaActual = estat.carregant ? estat.forca : 0.55f;
    const float diametre = 2.0f * FutbolBillar::radi;
    const float pasFix = 1.0f / 300.0f;

    // First simulation: the gold guide follows the selected player's real
    // movement at the currently chosen force and ends at the ball surface.
    FutbolBillar simJugador = estat;
    simJugador.forca = forcaActual;
    if (simJugador.dispara() == 0) return r;
    r.fitxa[0] = simJugador.p[seleccionada];
    r.nFitxa = 1;

    FutbolBillar estatImpacte = simJugador;
    bool impacteTrobat = false;
    for (int k = 1; k <= 720 && simJugador.moviment; ++k) {
        const FutbolBillar::Vec jugadorAbans = simJugador.p[seleccionada];
        const FutbolBillar::Vec pilotaAbans = simJugador.p[0];
        const FutbolBillar::Vec velocitatAbans = simJugador.v[seleccionada];
        const float dxAbans = pilotaAbans.x - jugadorAbans.x;
        const float dyAbans = pilotaAbans.y - jugadorAbans.y;
        const float distanciaAbans = std::sqrt(dxAbans * dxAbans + dyAbans * dyAbans);

        simJugador.pas(pasFix);

        const FutbolBillar::Vec jugadorDespres = simJugador.p[seleccionada];
        const FutbolBillar::Vec pilotaDespres = simJugador.p[0];
        const float dxDespres = pilotaDespres.x - jugadorDespres.x;
        const float dyDespres = pilotaDespres.y - jugadorDespres.y;
        const float distanciaDespres = std::sqrt(dxDespres * dxDespres + dyDespres * dyDespres);

        // The collision solver corrects overlaps to the sum of the radii.
        // Detect the first step in which the selected piece reaches the ball.
        const bool contacteAquestPas = distanciaAbans > diametre + 0.00001f &&
            distanciaDespres <= diametre + 0.002f;
        if (contacteAquestPas) {
            const float llargadaNormal = std::sqrt(dxDespres * dxDespres + dyDespres * dyDespres);
            const float velocitatAbansLong = FutbolBillar::llarg(velocitatAbans);
            if (llargadaNormal > 0.00001f && velocitatAbansLong > 0.00001f) {
                const float nx = dxDespres / llargadaNormal;
                const float ny = dyDespres / llargadaNormal;
                float alineacio = (velocitatAbans.x / velocitatAbansLong) * nx +
                    (velocitatAbans.y / velocitatAbansLong) * ny;
                if (alineacio < 0.0f) alineacio = 0.0f;
                if (alineacio > 1.0f) alineacio = 1.0f;
                r.alineacioContacte = alineacio;

                // End the player guide at its front surface, touching the ball.
                FutbolBillar::Vec puntContacte = {
                    jugadorDespres.x + nx * FutbolBillar::radi,
                    jugadorDespres.y + ny * FutbolBillar::radi
                };
                if (r.nFitxa < PrediccioFutbol::MAX_MOSTRES) {
                    const FutbolBillar::Vec anterior = r.fitxa[r.nFitxa - 1];
                    const float ex = puntContacte.x - anterior.x;
                    const float ey = puntContacte.y - anterior.y;
                    if (ex * ex + ey * ey > 0.00000001f)
                        r.fitxa[r.nFitxa++] = puntContacte;
                    else
                        r.fitxa[r.nFitxa - 1] = puntContacte;
                }
                estatImpacte = simJugador;
                impacteTrobat = FutbolBillar::llarg(simJugador.v[0]) > 0.00001f;
            }
            break;
        }

        bool quiet = true;
        for (auto v : simJugador.v)
            if (FutbolBillar::llarg(v) > 0.025f) { quiet = false; break; }

        // Always keep the final point when the player runs out of force, even
        // when that happens between regular preview samples.
        if (k % 24 == 0 || quiet) {
            if (r.nFitxa < PrediccioFutbol::MAX_MOSTRES)
                r.fitxa[r.nFitxa++] = jugadorDespres;
        }
        if (quiet) break;
    }

    if (!impacteTrobat) return r;
    r.hiHaContacte = true;

    // Match the billiards guide: 0 degrees is the maximum, but only half the
    // previous maximum length; increasingly oblique contacts shorten it fast.
    const float alineacio2 = r.alineacioContacte * r.alineacioContacte;
    const float llargadaMaximaPilota = 1.65f * alineacio2 * alineacio2;
    if (llargadaMaximaPilota <= 0.0001f) return r;

    // Second simulation: continue from the real impact direction, but reset
    // the outgoing speed to a fixed preview speed. Thus force only changes
    // the gold player-to-ball guide, never the cyan ball-guide length.
    FutbolBillar simPilota = estatImpacte;
    for (auto& v : simPilota.v) v = { 0.0f, 0.0f };
    const float velocitatSortida = FutbolBillar::llarg(estatImpacte.v[0]);
    if (velocitatSortida <= 0.00001f) return r;
    simPilota.v[0] = {
        estatImpacte.v[0].x / velocitatSortida * 6.0f,
        estatImpacte.v[0].y / velocitatSortida * 6.0f
    };
    simPilota.moviment = true;
    simPilota.acumulador = 0.0f;

    // Start the cyan guide at the football's current centre and accumulate
    // travelled distance, cutting its last segment to the angle-based limit.
    r.pilota[0] = estat.p[0];
    r.nPilota = 1;
    float recorregut = 0.0f;
    FutbolBillar::Vec puntAnterior = r.pilota[0];
    for (int k = 1; k <= 720 && simPilota.moviment; ++k) {
        const int events = simPilota.pas(pasFix);
        if (k % 6 == 0 || events != 0 || !simPilota.moviment) {
            const FutbolBillar::Vec punt = simPilota.p[0];
            const float dx = punt.x - puntAnterior.x;
            const float dy = punt.y - puntAnterior.y;
            const float tram = std::sqrt(dx * dx + dy * dy);
            if (tram > 0.00001f) {
                const float restant = llargadaMaximaPilota - recorregut;
                if (tram >= restant) {
                    const float t = restant / tram;
                    if (r.nPilota < PrediccioFutbol::MAX_MOSTRES) {
                        r.pilota[r.nPilota++] = {
                            puntAnterior.x + dx * t,
                            puntAnterior.y + dy * t
                        };
                    }
                    break;
                }
                if (r.nPilota >= PrediccioFutbol::MAX_MOSTRES) break;
                r.pilota[r.nPilota++] = punt;
                recorregut += tram;
                puntAnterior = punt;
            }
        }
        if (events & 4) break; // Goal reached.
        bool quiet = true;
        for (auto v : simPilota.v)
            if (FutbolBillar::llarg(v) > 0.025f) { quiet = false; break; }
        if (quiet) break;
    }
    return r;
}
