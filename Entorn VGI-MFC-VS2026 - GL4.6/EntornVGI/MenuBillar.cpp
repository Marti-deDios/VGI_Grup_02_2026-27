// MenuBillar.cpp : Menu principal del videojoc de billar 3D (veure MenuBillar.h)

#include "pch.h"
#include "MenuBillar.h"
#include "SkinBolaBlanca.h"
#include "FutbolBillar.h"
#include <algorithm>
#include <cmath>
#include <vector>
#include <fstream>
#include <sstream>
#include <wincodec.h>
#pragma comment(lib, "windowscodecs.lib")

// Carrega una imatge PNG com a textura OpenGL (definida a visualitzacio.cpp). Retorna 0 si no existeix.
GLint loadIMA_SOIL(const char* filename);

/* ------------------------------------------------------------------------- */
/*   TEXTOS I COLORS DEL MENU  (aqui podeu canviar-ho tot sense tocar codi)  */
/* ------------------------------------------------------------------------- */
namespace
{
	const wchar_t* const TITOL_JOC = L"BILLAR 3D";
	const wchar_t* const SUBTITOL_JOC = L"UNA TAULA. INFINITES POSSIBILITATS.";
	const wchar_t* const AJUDA_PRINCIPAL = L"F: PANTALLA COMPLETA / FINESTRA";

	const wchar_t* const ETIQUETES_PRINCIPAL[6] = { L"MODALITATS", L"NORMES DEL JOC", L"CONTROLS I AJUDA", L"EL MEU PERFIL", L"CR\u00c8DITS", L"SORTIR DEL JOC" };
	const wchar_t* const ETIQUETES_PAUSA[6] = { L"CONTINUAR", L"NORMES DEL JOC", L"REINICIAR PARTIDA", L"TORNAR A MODALITATS", L"MEN\u00da PRINCIPAL", L"SORTIR DEL JOC" };
	const wchar_t* const ETIQUETES_FINAL[2] = { L"REVENJA", L"MENÚ PRINCIPAL" };
	const wchar_t* const ETIQUETA_TORNAR = L"TORNAR";

	// ---- Pantalla CONTROLS: tecla / accio ----
	struct FilaControl { const wchar_t* tecla; const wchar_t* accio; };
	const FilaControl CONTROLS[] =
	{
		{ L"Moure el ratolí",                  L"Apuntar el tac (esquerra / dreta)" },
		{ L"A / D   o   fletxes",              L"Girar el tac amb més precisió" },
		{ L"Botó esquerre + arrossegar avall", L"Carregar la força del cop" },
		{ L"Deixar anar el botó",              L"Executar el tir" },
		{ L"Mantenir Espai",                   L"Carregar força i deixar anar per tirar" },
		{ L"1",                                L"Càmera de tir (darrere la bola blanca)" },
		{ L"2",                                L"Càmera superior" },
		{ L"V",                                L"Càmera lliure (arrossega i roda per fer zoom)" },
		{ L"R",                                L"Reiniciar la partida" },
		{ L"F",                                L"Pantalla completa" },
		{ L"Esc",                              L"Pausar / reprendre la partida" },
	};
	const int N_CONTROLS = (int)(sizeof(CONTROLS) / sizeof(CONTROLS[0]));

	// ---- Pantalla CREDITS: tipus 0 = espai, 1 = encapçalament, 2 = text normal ----
	struct LiniaCredits { const wchar_t* text; int tipus; };
	const LiniaCredits CREDITS[] =
	{
		{ L"DESENVOLUPAMENT",                              1 },
		{ L"Martí De Dios, Foix Torrents,",                 2 },
		{ L"Victor Titos, Núria Bruch,",                    2 },
		{ L"Sofía Atienza i Arnau Cuixart",                 2 },
		{ L"",                                             0 },
		{ L"ASSIGNATURA",                                  1 },
		{ L"Visualització Gràfica Interactiva",            2 },
		{ L"Escola d'Enginyeria - UAB",                    2 },
		{ L"",                                             0 },
		{ L"TECNOLOGIA",                                   1 },
		{ L"C++  ·  MFC  ·  OpenGL 4.6  ·  GLM  ·  GLEW  ·  SOIL2", 2 },
	};
	const int N_CREDITS = (int)(sizeof(CREDITS) / sizeof(CREDITS[0]));

	// ---- Colors (r,g,b,a) ----
	const float COLOR_DAURAT[4] = { 0.92f, 0.74f, 0.42f, 1.00f };
	const float COLOR_BLANC[4] = { 0.96f, 0.95f, 0.90f, 1.00f };
	const float COLOR_GRIS[4] = { 0.72f, 0.78f, 0.74f, 1.00f };
	const float COLOR_OMBRA[4] = { 0.00f, 0.00f, 0.00f, 0.65f };
	const float COLOR_OMBRA_BOTO[4] = { 0.00f, 0.00f, 0.00f, 0.40f };
	const float COLOR_BOTO[4] = { 0.08f, 0.27f, 0.20f, 0.96f };	// Verd tapet
	const float COLOR_BOTO_SEL[4] = { 0.15f, 0.44f, 0.31f, 1.00f };
	const float COLOR_VORA_BOTO[4] = { 0.55f, 0.42f, 0.15f, 1.00f };	// Fusta
	const float COLOR_VORA_SEL[4] = { 1.00f, 0.82f, 0.25f, 1.00f };	// Daurat
	const float COLOR_PANELL[4] = { 0.03f, 0.10f, 0.08f, 0.94f };
	const float COLOR_VORA_PANELL[4] = { 0.51f, 0.36f, 0.19f, 1.00f };
	const float COLOR_LINIA[4] = { 0.92f, 0.74f, 0.42f, 0.45f };
	const float COLOR_BARRA[4] = { 0.08f, 0.19f, 0.15f, 0.91f };
	const float COLOR_VERD_CLAR[4] = { 0.26f, 0.63f, 0.43f, 1.00f };

	// Mides (en unitats de disseny; es multipliquen per l'escala s)
	const float CAPCALERA_PANELL = 100.0f;
	const float ALTURA_FILA_CONTROLS = 40.0f;
	const float PEU_PANELL = 110.0f;

	float AlturaLiniaCredits(int tipus) { return (tipus == 0) ? 16.0f : 32.0f; }

	float AlturaContingutCredits()
	{
		float total = 0.0f;
		for (int i = 0; i < N_CREDITS; ++i) total += AlturaLiniaCredits(CREDITS[i].tipus);
		return total;
	}

	int Px(float mida, float s) { return (std::max)(8, (int)(mida * s + 0.5f)); }

	void Barreja(const float a[4], const float b[4], float t, float sortida[4])
	{
		for (int i = 0; i < 4; ++i) sortida[i] = a[i] + (b[i] - a[i]) * t;
	}

	// GeneraBitmapText: dibuixa el text amb GDI (Segoe UI, antialiasing en gris) i el
	// converteix a RGBA blanc amb l'alfa = intensitat del text.
	bool GeneraBitmapText(const std::wstring& text, int pxAlt, bool negreta,
		std::vector<unsigned char>& rgba, int& ampl, int& alt)
	{
		HDC dcPantalla = ::GetDC(NULL);
		HDC dc = ::CreateCompatibleDC(dcPantalla);
		::ReleaseDC(NULL, dcPantalla);
		if (dc == NULL) return false;

		HFONT font = ::CreateFontW(-pxAlt, 0, 0, 0, negreta ? FW_BOLD : FW_NORMAL, FALSE, FALSE, FALSE,
			DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
			DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
		HGDIOBJ fontAnterior = ::SelectObject(dc, font);

		SIZE mida = { 0, 0 };
		::GetTextExtentPoint32W(dc, text.c_str(), (int)text.size(), &mida);
		const int marge = 4;
		ampl = mida.cx + 2 * marge;
		alt = mida.cy + 2 * marge;

		bool correcte = false;
		if (mida.cx > 0 && mida.cy > 0 && ampl < 4096 && alt < 1024)
		{
			BITMAPINFO bmi;
			ZeroMemory(&bmi, sizeof(bmi));
			bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
			bmi.bmiHeader.biWidth = ampl;
			bmi.bmiHeader.biHeight = -alt;			// Negatiu: fila 0 = part superior
			bmi.bmiHeader.biPlanes = 1;
			bmi.bmiHeader.biBitCount = 32;
			bmi.bmiHeader.biCompression = BI_RGB;

			void* bits = NULL;
			HBITMAP bmp = ::CreateDIBSection(dc, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
			if (bmp != NULL && bits != NULL)
			{
				HGDIOBJ bmpAnterior = ::SelectObject(dc, bmp);
				const size_t nPixels = (size_t)ampl * (size_t)alt;
				ZeroMemory(bits, nPixels * 4);

				::SetBkMode(dc, TRANSPARENT);
				::SetTextColor(dc, RGB(255, 255, 255));
				::TextOutW(dc, marge, marge, text.c_str(), (int)text.size());
				::GdiFlush();

				const unsigned char* origen = (const unsigned char*)bits;
				rgba.resize(nPixels * 4);
				for (size_t i = 0; i < nPixels; ++i)
				{
					rgba[4 * i + 0] = 255;
					rgba[4 * i + 1] = 255;
					rgba[4 * i + 2] = 255;
					rgba[4 * i + 3] = origen[4 * i + 1];	// Canal verd = intensitat del text
				}
				correcte = true;
				::SelectObject(dc, bmpAnterior);
			}
			if (bmp != NULL) ::DeleteObject(bmp);
		}

		::SelectObject(dc, fontAnterior);
		::DeleteObject(font);
		::DeleteDC(dc);
		return correcte;
	}

	GLuint CompilaShader(GLenum tipus, const char* codi)
	{
		GLuint shader = glCreateShader(tipus);
		glShaderSource(shader, 1, &codi, NULL);
		glCompileShader(shader);
		GLint ok = 0;
		glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
		if (!ok)
		{
			char registre[1024];
			glGetShaderInfoLog(shader, sizeof(registre), NULL, registre);
			::OutputDebugStringA("MenuBillar: error compilant shader:\n");
			::OutputDebugStringA(registre);
			glDeleteShader(shader);
			return 0;
		}
		return shader;
	}

	// ---- Shaders del menu (incrustats al codi: no cal copiar cap fitxer .vert/.frag) ----
	const char* const VERTEX_MENU = R"GLSL(#version 330 core
layout(location = 0) in vec2 aPos;
uniform vec4 uRect;          // x, y, ample, alt (pixels, origen dalt a l'esquerra)
uniform vec2 uViewport;
out vec2 vUV;
void main()
{
	vec2 p = uRect.xy + aPos * uRect.zw;
	gl_Position = vec4(p.x / uViewport.x * 2.0 - 1.0, 1.0 - p.y / uViewport.y * 2.0, 0.0, 1.0);
	vUV = aPos;
}
)GLSL";

	const char* const FRAGMENT_MENU = R"GLSL(#version 330 core
in vec2 vUV;
uniform int uMode;           // 0 = color pla, 1 = text (alfa de la textura), 2 = rectangle arrodonit, 3 = imatge, 4 = fletxa
uniform vec4 uColor;
uniform vec4 uColor2;        // Color de la vora (mode 2)
uniform vec4 uRect;
uniform float uRadi;
uniform float uVora;
uniform sampler2D uTex;
out vec4 fragColor;
void main()
{
	if (uMode == 1)
	{
		float a = texture(uTex, vUV).a;
		fragColor = vec4(uColor.rgb, uColor.a * a);
	}
	else if (uMode == 2)
	{
		vec2 mig = uRect.zw * 0.5;
		vec2 p = (vUV - 0.5) * uRect.zw;
		vec2 d = abs(p) - (mig - vec2(uRadi));
		float dist = length(max(d, 0.0)) + min(max(d.x, d.y), 0.0) - uRadi;
		float cobert = 1.0 - smoothstep(-1.0, 0.0, dist);
		float vora = smoothstep(-uVora - 1.0, -uVora, dist);
		vec3 col = mix(uColor.rgb, uColor2.rgb, vora);
		float alfa = mix(uColor.a, uColor2.a, vora);
		fragColor = vec4(col, alfa * cobert);
	}
	else if (uMode == 3)
	{
		fragColor = texture(uTex, vUV) * uColor;          // imatge amb els seus propis colors
	}
	else if (uMode == 4)
	{
		// Fletxa (triangle) que apunta a la dreta; uRadi < 0 la gira cap a l'esquerra
		vec2 q = (vUV - 0.5) * 2.0;
		if (uRadi < 0.0) q.x = -q.x;
		float d1 = -(q.x + 0.55);
		float d2 = dot(q - vec2(-0.55, 0.80), normalize(vec2(0.80, 1.30)));
		float d3 = dot(q - vec2(-0.55, -0.80), normalize(vec2(0.80, -1.30)));
		float dist = max(d1, max(d2, d3));
		float aa = max(fwidth(dist), 0.0001);
		float cobert = 1.0 - smoothstep(-aa, aa, dist);
		fragColor = vec4(uColor.rgb, uColor.a * cobert);
	}
	else
	{
		fragColor = uColor;
	}
}
)GLSL";
}

/* ------------------------------------------------------------------------- */
/*                         ESTAT I ENTRADA (RATOLI / TECLAT)                 */
/* ------------------------------------------------------------------------- */

void CMenuBillar::MostraModalitats()
{
	MostraPrincipal();
	m_pantalla = PANT_MODALITATS;
}

void CMenuBillar::MostraPrincipal()
{
	m_normesDesDePartida = false;
	m_skinsAbansDeJugar = false;
	m_triaSkinEscacs = false;
	m_normesFutbol = false; m_normesEscacs = false;
	m_normesDesDeSelector = false;
	m_normesDesDePausa = false;
	m_pantalla = PANT_PRINCIPAL;
	m_seleccio = 0;
	m_ultimaOpcio = 0;
	m_premut = -1;
	for (float& a : m_anim) a = 0.0f;
	CarregaPerfils();
}

void CMenuBillar::MostraPausa()
{
	m_normesDesDePartida = false;
	m_normesDesDePausa = false;
	m_normesDesDeSelector = false;
	m_pasoHelp = 0;
	m_pantalla = PANT_PAUSA;
	m_seleccio = 0;
	m_premut = -1;
}

void CMenuBillar::MostraGuiaPartida()
{
	MostraPausa();
	ExecutaBoto(1);
	m_normesDesDePartida = true;
}

void CMenuBillar::MostraVictoria(int jugador, int finalEscacs)
{
	m_finalEscacs = finalEscacs;
	m_iniciVictoriaEscacs = GetTickCount64();
	m_guanyador = jugador;
	m_pantalla = PANT_VICTORIA;
	m_seleccio = 0;
	m_premut = -1;
}

void CMenuBillar::TornaEnrere()
{
	if (m_pantalla == PANT_EQUIPS_FUTBOL) {
        m_pantalla = PANT_MODALITATS;
        m_seleccio = 2; m_premut = -1;
        for (float& a : m_anim) a = 0.0f;
        return;
    }
	if (m_pantalla == PANT_SKINS && m_skinsAbansDeJugar) {
		m_skinsAbansDeJugar = false;
		m_triaSkinEscacs = false;
		m_skinMostrada = m_skinActiva;
		m_pantalla = PANT_MODALITATS;
		m_seleccio = 0;
		m_premut = -1;
		for (float& a : m_anim) a = 0.0f;
		return;
	}
	if (m_normesDesDeSelector) {
		m_normesDesDeSelector = false;
		m_pantalla = PANT_SELECTOR_NORMES;
		m_seleccio = m_normesFutbol ? 2 : (m_normesEscacs ? 1 : 0);
		m_normesFutbol = false; m_normesEscacs = false;
		m_premut = -1;
		for (float& a : m_anim) a = 0.0f;
		return;
	}
	if (m_pantalla == PANT_SELECTOR_NORMES || m_pantalla == PANT_MODALITATS) {
		m_seleccio = m_pantalla == PANT_SELECTOR_NORMES ? 1 : 0;
		m_pantalla = PANT_PRINCIPAL;
		m_premut = -1;
		for (float& a : m_anim) a = 0.0f;
		return;
	}
	if (m_normesDesDePausa)
	{
		m_normesDesDePausa = false;
		m_pantalla = PANT_PAUSA;
		m_seleccio = 1;
	}
	else
	{
		m_pantalla = PANT_PRINCIPAL;
		m_seleccio = m_ultimaOpcio;
	}
	m_premut = -1;
	for (float& a : m_anim) a = 0.0f;
}

CMenuBillar::Accio CMenuBillar::ExecutaBoto(int index)
{
	if (index < 0) return ACCIO_CAP;
	// VGI_PERFIL_V516: dos perfils locals i historial paginat.
	if (m_pantalla == PANT_PERFIL) {
		if (index == 0) return ACCIO_FOTO_PERFIL;
		if (index == 1) { m_perfilActiu = 1 - m_perfilActiu; m_paginaPerfil = 0; }
		if (index == 2 && m_paginaPerfil > 0) --m_paginaPerfil;
		if (index == 3 && (size_t)(m_paginaPerfil + 1) * 5 < m_historial.size()) ++m_paginaPerfil;
		if (index == 4) TornaEnrere();
		return ACCIO_CAP;
	}
	if (m_pantalla == PANT_MODALITATS) {
		if (index == 0) {
			m_triaSkinEscacs = false;
			m_skinsAbansDeJugar = true;
			m_pantalla = PANT_SKINS;
			m_skinMostrada = m_skinActiva;
			m_seleccio = 2;
			m_premut = -1;
			for (float& a : m_anim) a = 0.0f;
			return ACCIO_CAP;
		}
		if (index == 1) return ACCIO_ESCACS;
		if (index == 2) {
            m_pantalla = PANT_EQUIPS_FUTBOL;
            m_seleccio = 4; m_premut = -1;
            for (float& a : m_anim) a = 0.0f;
            return ACCIO_CAP;
        }
		if (index == 3) TornaEnrere();
		return ACCIO_CAP;
	}
	if (m_pantalla == PANT_EQUIPS_FUTBOL) {
        if (index >= 0 && index < 4) {
            const int j = index / 2;
            m_equipFutbol[j] = EquipacionsFutbol::seguent(m_equipFutbol[j], m_equipFutbol[1-j], index % 2 ? 1 : -1);
        }
        else if (index == 4) return ACCIO_FUTBOL;
        else if (index == 5) TornaEnrere();
        return ACCIO_CAP;
    }
	if (m_pantalla == PANT_SELECTOR_NORMES) {
		if (index == 3) { TornaEnrere(); return ACCIO_CAP; }
		if (index >= 0 && index < 3) {
			m_normesEscacs = index == 1;
			m_normesFutbol = index == 2;
			m_normesDesDeSelector = true;
			m_normesDesDePausa = false;
			m_pasoHelp = 1;
			m_pantalla = PANT_NORMES;
			m_seleccio = 0; m_premut = -1;
			for (float& a : m_anim) a = 0.0f;
		}
		return ACCIO_CAP;
	}

	if (m_pantalla == PANT_NORMES)
	{
		const int origen = m_normesDesDePausa ? 10 : 0;
		const int pagina = (std::max)(1, (std::min)(5, m_pasoHelp - origen));
		// Resume only if the guide was opened directly from the match.
		if (m_normesDesDePartida && (index == 2 || (index == 0 && pagina == 1) || (index == 1 && pagina == 5))) {
			m_normesDesDePartida = false;
			m_pasoHelp = 0;
			TornaEnrere();
			return ACCIO_CONTINUAR;
		}
		if (index >= 3 && index < 8) { m_pasoHelp = origen + index - 2; return ACCIO_CAP; }
		if (index == 0) {
			if (pagina > 1) m_pasoHelp = origen + pagina - 1;
			else { m_pasoHelp = 0; TornaEnrere(); }
		}
		else if (index == 1) {
			if (pagina < 5) m_pasoHelp = origen + pagina + 1;
			else { m_pasoHelp = 0; TornaEnrere(); }
		}
		else if (index == 2) { m_pasoHelp = 0; TornaEnrere(); }
		return ACCIO_CAP;
	}

	if (m_pantalla == PANT_PAUSA)
	{
		if (index == 0) return ACCIO_CONTINUAR;
		if (index == 1)
		{
			m_normesDesDePausa = true;
			m_pasoHelp = 11; // Guia d'escacs, pagina 1; 10 indica origen pausa.
			m_pantalla = PANT_NORMES;
			m_seleccio = 0;
			return ACCIO_CAP;
		}
		if (index == 2) return ACCIO_REINICIAR;
		if (index == 3) return ACCIO_MODALITATS;
		if (index == 4) return ACCIO_MENU;
		return ACCIO_SORTIR;
	}
	if (m_pantalla == PANT_SKINS)
	{
		if (m_triaSkinEscacs) {
			if (index == 0 || index == 1) m_skinMostrada = 1 - m_skinMostrada;
			else if (index == 2) return ACCIO_ESCACS;
			else if (index == 3) TornaEnrere();
			return ACCIO_CAP;
		}
		// 0 = fletxa esquerra, 1 = fletxa dreta, 2 = SELECCIONAR, 3 = TORNAR
		const int n = ControladorSkinBlanca::NumSkins();
		if (index == 0 && n > 0) m_skinMostrada = (m_skinMostrada + n - 1) % n;
		else if (index == 1 && n > 0) m_skinMostrada = (m_skinMostrada + 1) % n;
		else if (index == 2)
		{
			if (m_skinsAbansDeJugar)
			{
				return ACCIO_JUGAR_AMB_SKIN;
			}
			if (m_skinMostrada != m_skinActiva)
			{
				m_skinActiva = m_skinMostrada;
				return ACCIO_SELECCIONA_SKIN;
			}
		}
		else if (index == 3) TornaEnrere();
		return ACCIO_CAP;
	}
	if (m_pantalla == PANT_VICTORIA)
		return index == 0 ? ACCIO_REINICIAR : ACCIO_MENU;

	if (m_pantalla == PANT_PRINCIPAL)
	{
		if (index == 5) return ACCIO_SORTIR;
		m_ultimaOpcio = index;
		if (index == 0) { m_pantalla = PANT_MODALITATS; m_seleccio = 0; m_premut = -1; for (float& v : m_anim) v = 0.0f; return ACCIO_CAP; }
		if (index == 1) { m_normesFutbol = false; m_normesEscacs = false; m_normesDesDeSelector = false; m_normesDesDePausa = false; m_pantalla = PANT_SELECTOR_NORMES; }
		else if (index == 2) m_pantalla = PANT_CONTROLS;
		else if (index == 3) { m_pantalla = PANT_PERFIL; m_paginaPerfil = 0; }
		else if (index == 4) m_pantalla = PANT_CREDITS;
		m_seleccio = 0;
		m_premut = -1;
		for (float& v : m_anim) v = 0.0f;
		return ACCIO_CAP;
	}

	TornaEnrere();
	return ACCIO_CAP;
}

int CMenuBillar::BotoSota(float x, float y, const Disseny& d) const
{
	for (int i = 0; i < d.nBotons; ++i)
		if (d.boto[i].Conte(x, y)) return i;
	if (m_pantalla == PANT_NORMES) {
		const float s = d.s, gap = 8 * s;
		const float navX = d.panell.x + 38 * s, navY = d.panell.y + 91 * s;
		const float tabW = (d.panell.w - 76 * s - 4 * gap) / 5;
		for (int i = 0; i < 5; ++i) {
			const Rect tab = { navX + i * (tabW + gap), navY, tabW, 30 * s };
			if (tab.Conte(x, y)) return 3 + i;
		}
	}
	return -1;
}

void CMenuBillar::RatoliMou(int x, int y, int ampladaFinestra, int alcadaFinestra)
{
	Disseny d;
	CalculaDisseny(ampladaFinestra, alcadaFinestra, d);
	const int i = BotoSota((float)x, (float)y, d);
	if (i >= 0 && i < d.nBotons) m_seleccio = i;
}

void CMenuBillar::RatoliPrem(int x, int y, int ampladaFinestra, int alcadaFinestra)
{
	Disseny d;
	CalculaDisseny(ampladaFinestra, alcadaFinestra, d);
	m_premut = BotoSota((float)x, (float)y, d);
	if (m_premut >= 0 && m_premut < d.nBotons) m_seleccio = m_premut;
}

CMenuBillar::Accio CMenuBillar::RatoliSolta(int x, int y, int ampladaFinestra, int alcadaFinestra)
{
	Disseny d;
	CalculaDisseny(ampladaFinestra, alcadaFinestra, d);
	const int sota = BotoSota((float)x, (float)y, d);
	const int premut = m_premut;
	m_premut = -1;

	// Nomes s'activa si s'ha premut i deixat anar sobre el mateix boto
	if (sota >= 0 && sota == premut) return ExecutaBoto(sota);
	return ACCIO_CAP;
}

CMenuBillar::Accio CMenuBillar::TeclaPremuda(UINT nChar)
{
	const int n = (m_pantalla == PANT_PRINCIPAL || m_pantalla == PANT_EQUIPS_FUTBOL) ? 6 : m_pantalla == PANT_PERFIL ? 5 : m_pantalla == PANT_SKINS ? 4 : (m_pantalla == PANT_MODALITATS || m_pantalla == PANT_SELECTOR_NORMES) ? 4 : m_pantalla == PANT_PAUSA ? 6 : m_pantalla == PANT_VICTORIA ? 2 : m_pantalla == PANT_NORMES ? 3 : 1;

    if (m_pantalla == PANT_EQUIPS_FUTBOL) {
        if (nChar == VK_ESCAPE || nChar == VK_BACK) { TornaEnrere(); return ACCIO_CAP; }
        if (m_seleccio < 4 && (nChar == VK_LEFT || nChar == 'A')) return ExecutaBoto((m_seleccio / 2) * 2);
        if (m_seleccio < 4 && (nChar == VK_RIGHT || nChar == 'D')) return ExecutaBoto((m_seleccio / 2) * 2 + 1);
    }
	// VGI: H and Escape respect the screen the guide was opened from.
	if (m_pantalla == PANT_NORMES) {
		if (nChar == VK_LEFT || nChar == 'A') return ExecutaBoto(0);
		if (nChar == VK_RIGHT || nChar == 'D') return ExecutaBoto(1);
		if (nChar == VK_ESCAPE || nChar == VK_BACK || nChar == 'H' || nChar == 'h') return ExecutaBoto(2);
	}
	if (nChar == 'H' || nChar == 'h') {
		if (m_pantalla == PANT_PAUSA) return ExecutaBoto(1);
		return ACCIO_CAP;
	}
	switch (nChar)
	{
	case VK_UP:
	case 'W':
		m_seleccio = (m_seleccio + n - 1) % n;
		break;
	case VK_DOWN:
	case 'S':
		m_seleccio = (m_seleccio + 1) % n;
		break;
	case VK_LEFT:
	case 'A':
		if (m_pantalla == PANT_SKINS) return ExecutaBoto(0);		// skin anterior
		break;
	case VK_RIGHT:
	case 'D':
		if (m_pantalla == PANT_SKINS) return ExecutaBoto(1);		// skin seguent
		break;
	case VK_RETURN:
	case VK_SPACE:
		return ExecutaBoto(m_seleccio);
	case VK_ESCAPE:
	case VK_BACK:
		if (m_pantalla == PANT_PAUSA) return ACCIO_CONTINUAR;
		if (m_pantalla == PANT_MODALITATS || m_pantalla == PANT_SELECTOR_NORMES || m_pantalla == PANT_NORMES || m_pantalla == PANT_CONTROLS || m_pantalla == PANT_CREDITS || m_pantalla == PANT_PERFIL || m_pantalla == PANT_SKINS) TornaEnrere();
		break;
	}
	return ACCIO_CAP;
}

/* ------------------------------------------------------------------------- */
/*                                   DISSENY                                 */
/* ------------------------------------------------------------------------- */

void CMenuBillar::CalculaDisseny(int w, int h, Disseny& d) const
{
	d.w = (float)w;
	d.h = (float)h;
	float s = (std::min)(h / 760.0f, w / 1100.0f);
	s = (std::max)(0.45f, (std::min)(2.5f, s));
	d.s = s;
	d.nBotons = 0;
	d.panell = Rect{ 0, 0, 0, 0 };
	d.titolY = d.subtitolY = 0.0f;
	for (int i = 0; i < 7; ++i) d.boto[i] = Rect{ 0, 0, 0, 0 };

	if (m_pantalla == PANT_PRINCIPAL || m_pantalla == PANT_MODALITATS || m_pantalla == PANT_SELECTOR_NORMES)
	{
		const float ample = 510.0f * s;
		d.panell = Rect{ (d.w - ample) * 0.5f, (d.h - 650.0f * s) * 0.5f, ample, 650.0f * s };
		d.titolY = d.panell.y + 125.0f * s;
		d.subtitolY = d.panell.y + 185.0f * s;
		if (m_pantalla == PANT_PRINCIPAL)
		{
			d.nBotons = 6;
			const float iniciY = 220.0f;
			const float pasY = 61.0f;
			const float altBoto = 49.0f;
			for (int i = 0; i < d.nBotons; ++i)
				d.boto[i] = Rect{ d.panell.x + 38.0f * s, d.panell.y + (iniciY + i * pasY) * s, ample - 76.0f * s, altBoto * s };
		}
		else
		{
			d.nBotons = 4;
			for (int i = 0; i < d.nBotons; ++i)
				d.boto[i] = Rect{ d.panell.x + 38.0f * s, d.panell.y + (225.0f + i * 69.0f) * s, ample - 76.0f * s, 55.0f * s };
		}
	}
    else if (m_pantalla == PANT_EQUIPS_FUTBOL)
    {
        const float pw = 860.0f * s, ph = 510.0f * s;
        d.panell = Rect{ (d.w-pw)*0.5f, (d.h-ph)*0.5f, pw, ph };
        const Rect& p = d.panell;
        d.nBotons = 6;
        for (int j=0; j<2; ++j) {
            const float x = p.x + (40.0f + j*400.0f)*s;
            d.boto[j*2] = Rect{ x+12*s, p.y+215*s, 48*s, 58*s };
            d.boto[j*2+1] = Rect{ x+300*s, p.y+215*s, 48*s, 58*s };
        }
        d.boto[4] = Rect{ p.x+460*s, p.y+425*s, 350*s, 52*s };
        d.boto[5] = Rect{ p.x+50*s, p.y+425*s, 230*s, 52*s };
    }
	else if (m_pantalla == PANT_SKINS)
	{
		const float amplada = 820.0f * s;
		const float alcada = 490.0f * s;
		d.panell = Rect{ (d.w - amplada) * 0.5f, (d.h - alcada) * 0.5f, amplada, alcada };
		const Rect& p = d.panell;
		d.nBotons = 4;
		d.boto[0] = Rect{ p.x + 20.0f * s, p.y + 226.0f * s, 52.0f * s, 76.0f * s };
		d.boto[1] = Rect{ p.x + 372.0f * s, p.y + 226.0f * s, 52.0f * s, 76.0f * s };
		d.boto[2] = Rect{ p.x + 478.0f * s, p.y + 292.0f * s, 284.0f * s, 46.0f * s };
		d.boto[3] = Rect{ p.x + 478.0f * s, p.y + 354.0f * s, 284.0f * s, 44.0f * s };
	}
	else if (m_pantalla == PANT_PERFIL)
	{
		const float pw = 1000.0f * s, ph = 676.0f * s;
		d.panell = Rect{ (d.w - pw) * 0.5f,(d.h - ph) * 0.5f,pw,ph };
		const Rect& p = d.panell;
		d.nBotons = 5;
		d.boto[0] = Rect{ p.x + 650 * s,p.y + 87 * s,150 * s,42 * s };
		d.boto[1] = Rect{ p.x + 814 * s,p.y + 87 * s,150 * s,42 * s };
		d.boto[2] = Rect{ p.x + 36 * s,p.y + 618 * s,126 * s,38 * s };
		d.boto[3] = Rect{ p.x + 174 * s,p.y + 618 * s,126 * s,38 * s };
		d.boto[4] = Rect{ p.x + 814 * s,p.y + 618 * s,150 * s,38 * s };
	}
	else
	{
		const bool controls = (m_pantalla == PANT_CONTROLS);
		const bool credits = (m_pantalla == PANT_CREDITS);
		const bool guiaEscacs = m_pantalla == PANT_NORMES; // guia paginada per a totes les modalitats
		const float contingut = controls ? N_CONTROLS * ALTURA_FILA_CONTROLS :
			credits ? AlturaContingutCredits() : m_pantalla == PANT_NORMES ? 330.0f : 250.0f;
		const float amplada = (controls ? 1000.0f : guiaEscacs ? 900.0f : 760.0f) * s;
		const float alcada = guiaEscacs ? 650.0f * s : (m_pantalla == PANT_PAUSA ? 610.0f * s : (CAPCALERA_PANELL + contingut + PEU_PANELL) * s);
		d.panell = Rect{ (d.w - amplada) * 0.5f, (d.h - alcada) * 0.5f, amplada, alcada };
		const bool pausa = m_pantalla == PANT_PAUSA;
		const bool final = m_pantalla == PANT_VICTORIA;
		d.nBotons = pausa ? 6 : final ? 2 : guiaEscacs ? 3 : 1;
		if (guiaEscacs)
		{
			const float yPeu = d.panell.y + 580.0f * s;
			d.boto[0] = Rect{ d.panell.x + 42.0f * s, yPeu, 62.0f * s, 46.0f * s };
			d.boto[1] = Rect{ d.panell.x + 124.0f * s, yPeu, 230.0f * s, 46.0f * s };
			d.boto[2] = Rect{ d.panell.x + d.panell.w - 254.0f * s, yPeu, 212.0f * s, 46.0f * s };
		}
		else
		{
			const float ampladaBoto = (pausa || final ? 340.0f : 260.0f) * s;
			for (int i = 0; i < d.nBotons; ++i)
			{
				const float y = (pausa || final) ? d.panell.y + (136.0f + i * 68.0f) * s : d.panell.y + alcada - 82.0f * s;
				d.boto[i] = Rect{ (d.w - ampladaBoto) * 0.5f, y, ampladaBoto, 54.0f * s };
			}
		}
	}
}

namespace
{
	const wchar_t* const FITXER_PERFILS = L"perfils_billar.txt";

	std::wstring FormatTempsMitja(int segonsTotals, int partidesJugades)
	{
		if (partidesJugades <= 0 || segonsTotals <= 0)
			return L"00:00";
		const int mitjana = segonsTotals / partidesJugades;
		const int min = mitjana / 60;
		const int seg = mitjana % 60;
		wchar_t buf[32];
		swprintf_s(buf, L"%02d:%02d", min, seg);
		return std::wstring(buf);
	}
}

const CMenuBillar::PerfilJugador& CMenuBillar::ObtePerfil(int indexJugador) const
{
	return (indexJugador == 1) ? m_perfils[1] : m_perfils[0];
}

void CMenuBillar::RegistraPartida(int indexJugador, int duradaSegons, bool guanyada)
{
	const int idx = (indexJugador == 1) ? 1 : 0;
	if (duradaSegons < 0) duradaSegons = 0;
	m_perfils[idx].partidesJugades += 1;
	m_perfils[idx].segonsTotals += duradaSegons;
	if (guanyada) m_perfils[idx].partidesGuanyades += 1;
	DesaPerfils();
}

void CMenuBillar::DesaPerfils() const
{
	std::wofstream out(FITXER_PERFILS);
	if (!out.is_open()) return;
	for (int i = 0; i < 2; ++i)
	{
		out << m_perfils[i].nom << L"\n"
			<< m_perfils[i].rutaFoto << L"\n"
			<< m_perfils[i].partidesJugades << L"\n"
			<< m_perfils[i].partidesGuanyades << L"\n"
			<< m_perfils[i].segonsTotals << L"\n";
	}
}

void CMenuBillar::CarregaPerfils()
{
	std::wifstream in(FITXER_PERFILS);
	if (!in.is_open()) return;
	for (int i = 0; i < 2; ++i)
	{
		std::wstring nom, ruta;
		int jugades = 0, guanyades = 0, segons = 0;
		if (!std::getline(in, nom)) break;
		if (!std::getline(in, ruta)) break;
		if (!(in >> jugades >> guanyades >> segons)) break;
		std::wstring restant;
		std::getline(in, restant);
		if (!nom.empty()) m_perfils[i].nom = nom;
		m_perfils[i].rutaFoto = ruta;
		m_perfils[i].partidesJugades = (jugades > 0) ? jugades : 0;
		m_perfils[i].partidesGuanyades = (guanyades > 0) ? guanyades : 0;
		m_perfils[i].segonsTotals = (segons > 0) ? segons : 0;
	}
}

/* ------------------------------------------------------------------------- */
/*                                    DIBUIX                                 */
/* ------------------------------------------------------------------------- */

void CMenuBillar::Dibuixa(int w, int h, const HUDInfo* hud)
{
	if (w <= 0 || h <= 0) return;
	if (!InicialitzaGL()) return;

	// ---- Temps per a l'animacio de ressaltat ----
	const ULONGLONG ara = GetTickCount64();
	float dt = (m_ultimTemps == 0) ? 0.016f : (float)(ara - m_ultimTemps) / 1000.0f;
	m_ultimTemps = ara;
	dt = (std::min)(dt, 0.1f);

	// Les textures depenen de la mida de la finestra: es regeneren quan canvia
	if (w != m_ampladaAnt || h != m_alcadaAnt)
	{
		NetejaTextos();
		m_ampladaAnt = w;
		m_alcadaAnt = h;
	}

	Disseny d;
	CalculaDisseny(w, h, d);

	for (int i = 0; i < 7; ++i)
	{
		const float objectiu = (i == m_seleccio && i < d.nBotons) ? 1.0f : 0.0f;
		m_anim[i] += (objectiu - m_anim[i]) * (std::min)(1.0f, dt * 14.0f);
	}

	// ---- Guardem l'estat OpenGL que modifiquem, per no alterar l'escena 3D ----
	GLint programaAnt = 0, textureAnt = 0, unitatAnt = 0, vaoAnt = 0;
	GLint viewportAnt[4] = { 0, 0, w, h };
	glGetIntegerv(GL_VIEWPORT, viewportAnt);
	glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vaoAnt);
	GLint blendSrcRGB = 0, blendDstRGB = 0, blendSrcA = 0, blendDstA = 0;
	glGetIntegerv(GL_CURRENT_PROGRAM, &programaAnt);
	glGetIntegerv(GL_ACTIVE_TEXTURE, &unitatAnt);
	glActiveTexture(GL_TEXTURE0);
	glGetIntegerv(GL_TEXTURE_BINDING_2D, &textureAnt);
	glGetIntegerv(GL_BLEND_SRC_RGB, &blendSrcRGB);
	glGetIntegerv(GL_BLEND_DST_RGB, &blendDstRGB);
	glGetIntegerv(GL_BLEND_SRC_ALPHA, &blendSrcA);
	glGetIntegerv(GL_BLEND_DST_ALPHA, &blendDstA);
	const GLboolean teDepth = glIsEnabled(GL_DEPTH_TEST);
	const GLboolean teCull = glIsEnabled(GL_CULL_FACE);
	const GLboolean teBlend = glIsEnabled(GL_BLEND);
	const GLboolean teScissor = glIsEnabled(GL_SCISSOR_TEST);

	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
	glDisable(GL_SCISSOR_TEST);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glViewport(0, 0, w, h);

	glUseProgram(m_programa);
	glUniform2f(m_uViewport, (float)w, (float)h);
	glUniform1i(m_uTex, 0);
	glBindVertexArray(m_vao);

	if (hud)
	{
		DibuixaHUDIntern(d, *hud);
	}
	else
	{
		const float vel[4] = { 0.0f, 0.0f, 0.0f, m_pantalla == PANT_PRINCIPAL ? 0.18f : 0.58f };
		glUniform1i(m_uMode, 0);
		Pla(0.0f, 0.0f, d.w, d.h, vel);
		switch (m_pantalla)
		{
		case PANT_SELECTOR_NORMES: case PANT_MODALITATS: case PANT_PRINCIPAL: DibuixaPrincipal(d); break;
		case PANT_NORMES: DibuixaNormes(d); break;
		case PANT_CONTROLS: DibuixaControls(d); break;
		case PANT_CREDITS: DibuixaCredits(d); break;
		case PANT_PAUSA: DibuixaPausa(d); break;
		case PANT_VICTORIA: DibuixaVictoria(d); break;
		case PANT_PERFIL: DibuixaPerfil(d); break;
		case PANT_SKINS: DibuixaSkins(d); break;
		case PANT_EQUIPS_FUTBOL: DibuixaEquipsFutbol(d); break;
		}
	}

	// ---- Restaurem l'estat OpenGL ----
	glBindVertexArray((GLuint)vaoAnt);
	glBindTexture(GL_TEXTURE_2D, (GLuint)textureAnt);
	glActiveTexture((GLenum)unitatAnt);
	glUseProgram((GLuint)programaAnt);
	glBlendFuncSeparate((GLenum)blendSrcRGB, (GLenum)blendDstRGB, (GLenum)blendSrcA, (GLenum)blendDstA);
	if (!teBlend) glDisable(GL_BLEND);
	if (teDepth) glEnable(GL_DEPTH_TEST);
	if (teCull) glEnable(GL_CULL_FACE);
	if (teScissor) glEnable(GL_SCISSOR_TEST);
	glViewport(viewportAnt[0], viewportAnt[1], viewportAnt[2], viewportAnt[3]);
}

void CMenuBillar::DibuixaPrincipal(const Disseny& d)
{
	const float s = d.s;
	const Rect& p = d.panell;
	const float centreX = p.x + p.w * 0.5f;
	RectArrodonit(p, COLOR_PANELL, COLOR_VORA_PANELL, 20.0f * s, 2.0f * s);
	DibuixaText(L"BILLIARDS ARENA", centreX, p.y + 45.0f * s, Px(18.0f, s), true, COLOR_DAURAT, 1);
	Pla(p.x + 44.0f * s, p.y + 75.0f * s, p.w - 88.0f * s, 1.0f * s, COLOR_LINIA);
	DibuixaText((m_pantalla == PANT_SELECTOR_NORMES ? L"NORMES" : (m_pantalla == PANT_MODALITATS ? L"JOCS" : TITOL_JOC)), centreX + 2.0f * s, d.titolY + 3.0f * s, Px(71.0f, s), true, COLOR_OMBRA, 1);
	DibuixaText((m_pantalla == PANT_SELECTOR_NORMES ? L"NORMES" : (m_pantalla == PANT_MODALITATS ? L"JOCS" : TITOL_JOC)), centreX, d.titolY, Px(71.0f, s), true, COLOR_BLANC, 1);
	DibuixaText(m_pantalla == PANT_SELECTOR_NORMES ? L"TRIA LES NORMES QUE VOLS CONSULTAR" : SUBTITOL_JOC, centreX, d.subtitolY, Px(19.0f, s), true, COLOR_DAURAT, 1);
	for (int i = 0; i < d.nBotons; ++i)
		DibuixaBoto(d.boto[i], (m_pantalla == PANT_MODALITATS || m_pantalla == PANT_SELECTOR_NORMES) ? (i == 0 ? L"BILLAR CL\u00c0SSIC" : i == 1 ? L"CHESS BILLIARDS" : i == 2 ? L"FOOTBALL BILLIARDS" : L"TORNAR") : ETIQUETES_PRINCIPAL[i], m_anim[i], s);
	Pla(p.x + 44.0f * s, p.y + p.h - 50.0f * s, p.w - 88.0f * s, 1.0f * s, COLOR_LINIA);
	DibuixaText(AJUDA_PRINCIPAL, centreX, p.y + p.h - 26.0f * s, Px(14.0f, s), false, COLOR_GRIS, 1);
}

void CMenuBillar::DibuixaNormes(const Disseny& d)
{
	const float s = d.s;
	const Rect& p = d.panell;
	const float cx = d.w * 0.5f;
	const float gold[4] = { 0.91f,0.72f,0.36f,1.0f };
	const float goldSoft[4] = { 0.53f,0.40f,0.20f,1.0f };
	const float ivory[4] = { 0.94f,0.94f,0.88f,1.0f };
	const float muted[4] = { 0.62f,0.70f,0.65f,1.0f };
	const float deep[4] = { 0.035f,0.105f,0.080f,1.0f };
	const float card[4] = { 0.065f,0.17f,0.13f,1.0f };
	const float card2[4] = { 0.085f,0.205f,0.155f,1.0f };
	const float edge[4] = { 0.22f,0.38f,0.29f,1.0f };
	const float blue[4] = { 0.23f,0.43f,0.78f,1.0f };
	const float red[4] = { 0.72f,0.25f,0.22f,1.0f };
	const float verd[4] = { 0.43f,0.86f,0.57f,1.0f };

	const bool chess = m_normesEscacs;
	const bool football = m_normesFutbol;
	const int page = (std::max)(1, (std::min)(5, m_pasoHelp >= 10 ? m_pasoHelp - 10 : m_pasoHelp));
	const wchar_t* mode = chess ? L"CHESS BILLIARDS" : (football ? L"FOOTBALL BILLIARDS" : L"BILLAR CLÀSSIC");

	// Main surface and subtle inset border.
	RectArrodonit(p, COLOR_PANELL, COLOR_VORA_PANELL, 24.0f * s, 2.0f * s);
	Rect inner = { p.x + 8 * s,p.y + 8 * s,p.w - 16 * s,p.h - 16 * s };
	RectArrodonit(inner, deep, edge, 19 * s, 0.8f * s);

	// Header: brand, mode tag and title.
	DibuixaText(L"GUIA DE JOC", p.x + 38 * s, p.y + 39 * s, Px(28 * s, 1), true, gold, 0);
	RectArrodonit(Rect{ p.x + p.w - 218 * s,p.y + 20 * s,178 * s,28 * s }, card2, edge, 13 * s, 0.7f * s);
	DibuixaText(mode, p.x + p.w - 129 * s, p.y + 34 * s, Px(10 * s, 1), true, ivory, 1);
	DibuixaText(L"Tot el que necessites per jugar millor", p.x + 38 * s, p.y + 68 * s, Px(13 * s, 1), false, muted, 0);

	// Four-stage progress navigation.
	const float navY = p.y + 91 * s, navX = p.x + 38 * s, navW = p.w - 76 * s;
	const float gap = 8 * s, tabW = (navW - 4 * gap) / 5;
	const wchar_t* tabs[5] = { L"01 OBJECTIU",L"02 JUGADA",L"03 PUNTS",L"04 FALTES",L"05 COMANDAMENTS" };
	for (int i = 0; i < 5; ++i) {
		const bool active = (i + 1) == page;
		const float* bg = active ? gold : card;
		const float* fg = active ? deep : muted;
		RectArrodonit(Rect{ navX + i * (tabW + gap),navY,tabW,30 * s }, bg, active ? gold : edge, 9 * s, 0.8 * s);
		DibuixaText(tabs[i], navX + i * (tabW + gap) + tabW * 0.5f, navY + 15 * s, Px(10 * s, 1), true, fg, 1);
	}

	const wchar_t* chessTitle[4] = { L"COM ES GUANYA",L"LES PECES",L"PUNTUACIÓ",L"FALTES I PENALITZACIONS" };
	const wchar_t* footballTitle[4] = { L"OBJECTIU DEL PARTIT",L"SELECCIÓ I TIR",L"COM MARCAR",L"CONTROLS DE CÀMERA" };
	const wchar_t* classicTitle[4] = { L"OBJECTIU I BOLES",L"TORNS DE JOC",L"FALTES",L"BLANCA I BOLA NEGRA" };
	const wchar_t* title = page == 5 ? L"COMANDAMENTS" : (chess ? chessTitle[page - 1] : (football ? footballTitle[page - 1] : classicTitle[page - 1]));
	DibuixaText(title, p.x + 40 * s, p.y + 151 * s, Px(22 * s, 1), true, ivory, 0);

	if (page == 5) {
		const Rect controls = { p.x + 32 * s, p.y + 172 * s, p.w - 64 * s, 344 * s };
		RectArrodonit(controls, card, edge, 17 * s, 1 * s);
		const FilaControl classic[] = {
			{ L"Ratol\u00ed / A D / fletxes", L"Apuntar el tac" },
			{ L"Clic esquerre + arrossegar", L"Carregar el cop; deixar anar per tirar" },
			{ L"Espai", L"Mantenir per carregar; deixar anar per tirar" },
			{ L"1 / 2 / V", L"C\u00e0mera de tir / superior / lliure" },
			{ L"Ratol\u00ed / I K / J L", L"Recol\u00b7locar la blanca quan est\u00e0 en m\u00e0" },
			{ L"Enter", L"Confirmar la posici\u00f3 de la blanca" },
			{ L"R / F", L"Reiniciar / pantalla completa" },
			{ L"H / Esc", L"Obrir la guia / tancar la guia" }
		};
		const FilaControl escacs[] = {
			{ L"Ratol\u00ed / A D / fletxes", L"Apuntar el tac" },
			{ L"Clic esquerre + arrossegar", L"Carregar el cop; deixar anar per tirar" },
			{ L"Espai", L"Mantenir per carregar; deixar anar per tirar" },
			{ L"1 / 2 / V", L"C\u00e0mera de tir / superior / lliure" },
			{ L"Ratol\u00ed / I K / J L", L"Recol\u00b7locar la blanca quan est\u00e0 en m\u00e0" },
			{ L"C / W A S D", L"Passeig per la sala / moure's" },
			{ L"R / F", L"Reiniciar / pantalla completa" },
			{ L"H / Esc", L"Obrir la guia / tancar la guia" }
		};
		const FilaControl futbol[] = {
			{ L"Clic esquerre", L"Seleccionar una fitxa del teu equip" },
			{ L"Q E / fletxes esquerra-dreta", L"Canviar la fitxa seleccionada" },
			{ L"Ratol\u00ed / A D", L"Apuntar el tac" },
			{ L"Clic esquerre + arrossegar", L"Carregar el cop; deixar anar per tirar" },
			{ L"Espai", L"Mantenir per carregar; deixar anar per tirar" },
			{ L"1 / 2", L"C\u00e0mera de tir / superior" },
			{ L"R / F", L"Reiniciar / pantalla completa" },
			{ L"H / Esc", L"Obrir la guia / tancar la guia" }
		};
		const FilaControl* files = chess ? escacs : (football ? futbol : classic);
		for (int i = 0; i < 8; ++i) {
			const float y = controls.y + (18 + i * 39) * s;
			const Rect row = { controls.x + 12 * s, y, controls.w - 24 * s, 35 * s };
			RectArrodonit(row, card2, edge, 7 * s, 0.6f * s);
			DibuixaText(files[i].tecla, row.x + 12 * s, y + 17 * s, Px(12 * s, 1), true, gold, 0);
			DibuixaText(files[i].accio, row.x + 340 * s, y + 17 * s, Px(12 * s, 1), false, ivory, 0);
		}
	} else {
	// Content stage: a dedicated illustrated panel plus three concise rule cards.
	const Rect body = { p.x + 32 * s,p.y + 172 * s,p.w - 64 * s,344 * s };
	RectArrodonit(body, card, edge, 17 * s, 1 * s);
	const Rect art = { body.x + 14 * s,body.y + 14 * s,196 * s,body.h - 28 * s };
	RectArrodonit(art, card2, edge, 13 * s, 0.8 * s);

	const float ax = art.x + art.w * 0.5f;
	const float ay = art.y + art.h * 0.43f;

	// Bespoke vector-style illustration for each mode.

	// Il·lustracio diferent per a cadascuna de les quatre pestanyes.
	const float pocket[4] = { 0.018f,0.035f,0.027f,1.0f };

	if (page == 1)
	{
		// OBJECTIU: representacio de la zona de joc.
		if (chess)
		{
			const float sq = 25 * s;
			const float bx = ax - 50 * s;
			const float by = ay - 50 * s;

			for (int row = 0; row < 4; ++row)
				for (int col = 0; col < 4; ++col)
					Pla(bx + col * sq, by + row * sq, sq, sq,
						((row + col) % 2 == 0) ? ivory : deep);

			RectArrodonit(Rect{ ax - 12 * s,ay - 12 * s,24 * s,24 * s },
				gold, gold, 12 * s, 0);
			DibuixaText(L"REI", ax, by + 4 * sq + 28 * s,
				Px(14 * s, 1), true, gold, 1);
		}
		else if (football)
		{
			RectArrodonit(Rect{ art.x + 18 * s,ay - 65 * s,art.w - 36 * s,130 * s },
				deep, edge, 9 * s, 1 * s);
			Pla(ax, ay - 63 * s, 2 * s, 126 * s, ivory);
			RectArrodonit(Rect{ ax - 14 * s,ay - 14 * s,28 * s,28 * s },
				gold, ivory, 14 * s, 1 * s);
			RectArrodonit(Rect{ art.x + 22 * s,ay - 20 * s,15 * s,40 * s },
				ivory, ivory, 3 * s, 0);
			RectArrodonit(Rect{ art.x + art.w - 37 * s,ay - 20 * s,15 * s,40 * s },
				ivory, ivory, 3 * s, 0);
			DibuixaText(L"PORTERIA", ax, art.y + art.h - 36 * s,
				Px(12 * s, 1), true, gold, 1);
		}
		else
		{
			RectArrodonit(Rect{ art.x + 18 * s,ay - 58 * s,art.w - 36 * s,116 * s },
				verd, edge, 12 * s, 2 * s);

			const float pxs[4] = { art.x + 24 * s,art.x + art.w - 24 * s,
				art.x + 24 * s,art.x + art.w - 24 * s };
			const float pys[4] = { ay - 52 * s,ay - 52 * s,ay + 52 * s,ay + 52 * s };

			for (int i = 0; i < 4; ++i)
				RectArrodonit(Rect{ pxs[i] - 6 * s,pys[i] - 6 * s,12 * s,12 * s },
					pocket, pocket, 6 * s, 0);

			RectArrodonit(Rect{ ax - 40 * s,ay - 10 * s,20 * s,20 * s },
				ivory, ivory, 10 * s, 0);
			RectArrodonit(Rect{ ax + 4 * s,ay - 10 * s,20 * s,20 * s },
				gold, gold, 10 * s, 0);
			DibuixaText(L"OBJECTIU", ax, art.y + art.h - 36 * s,
				Px(12 * s, 1), true, gold, 1);
		}
	}
	else if (page == 2)
	{
		// JUGADA: representacio del moviment.
		if (chess)
		{
			RectArrodonit(Rect{ ax - 55 * s,ay - 48 * s,110 * s,96 * s },
				deep, edge, 10 * s, 1 * s);

			Pla(ax - 35 * s, ay + 15 * s, 70 * s, 3 * s, gold);
			RectArrodonit(Rect{ ax - 43 * s,ay - 38 * s,22 * s,22 * s },
				ivory, ivory, 4 * s, 0);
			RectArrodonit(Rect{ ax + 20 * s,ay + 10 * s,22 * s,22 * s },
				gold, gold, 4 * s, 0);
			DibuixaText(L"MOVIMENT", ax, art.y + art.h - 36 * s,
				Px(12 * s, 1), true, gold, 1);
		}
		else if (football)
		{
			Pla(ax - 55 * s, ay, 110 * s, 3 * s, gold);
			RectArrodonit(Rect{ ax - 55 * s,ay - 12 * s,24 * s,24 * s },
				blue, ivory, 12 * s, 1 * s);
			RectArrodonit(Rect{ ax + 30 * s,ay - 12 * s,24 * s,24 * s },
				gold, ivory, 12 * s, 1 * s);
			Pla(ax - 25 * s, ay - 28 * s, 50 * s, 2 * s, ivory);
			DibuixaText(L"TIR", ax, art.y + art.h - 36 * s,
				Px(14 * s, 1), true, gold, 1);
		}
		else
		{
			RectArrodonit(Rect{ art.x + 18 * s,ay - 48 * s,art.w - 36 * s,96 * s },
				verd, edge, 10 * s, 1 * s);
			RectArrodonit(Rect{ ax - 55 * s,ay - 10 * s,20 * s,20 * s },
				ivory, ivory, 10 * s, 0);
			RectArrodonit(Rect{ ax + 28 * s,ay - 10 * s,20 * s,20 * s },
				gold, gold, 10 * s, 0);
			Pla(ax - 65 * s, ay - 32 * s, 125 * s, 2 * s, gold);
			DibuixaText(L"EL TORN", ax, art.y + art.h - 36 * s,
				Px(12 * s, 1), true, gold, 1);
		}
	}
	else if (page == 3)
	{
		// PUNTS: representacio de la puntuacio.
		RectArrodonit(Rect{ ax - 65 * s,ay - 48 * s,130 * s,96 * s },
			deep, edge, 12 * s, 1 * s);

		DibuixaText(chess ? L"PUNTS" : (football ? L"GOLS" : L"MARCADOR"),
			ax, ay - 25 * s, Px(15 * s, 1), true, gold, 1);

		RectArrodonit(Rect{ ax - 48 * s,ay - 10 * s,40 * s,35 * s },
			card2, edge, 7 * s, 1 * s);
		RectArrodonit(Rect{ ax + 8 * s,ay - 10 * s,40 * s,35 * s },
			card2, edge, 7 * s, 1 * s);

		DibuixaText(L"1", ax - 28 * s, ay + 8 * s,
			Px(20 * s, 1), true, ivory, 1);
		DibuixaText(L"2", ax + 28 * s, ay + 8 * s,
			Px(20 * s, 1), true, ivory, 1);

		DibuixaText(chess ? L"VALOR DE PECES" :
			(football ? L"MARCADOR" : L"PUNTUACIÓ"),
			ax, art.y + art.h - 36 * s, Px(11 * s, 1), true, gold, 1);
	}
	else
	{
		// FALTES: senyal d'advertiment.
		RectArrodonit(Rect{ ax - 55 * s,ay - 48 * s,110 * s,96 * s },
			deep, edge, 12 * s, 1 * s);

		RectArrodonit(Rect{ ax - 20 * s,ay - 35 * s,40 * s,60 * s },
			red, red, 12 * s, 0);
		Pla(ax - 3 * s, ay - 23 * s, 6 * s, 27 * s, ivory);
		RectArrodonit(Rect{ ax - 3 * s,ay + 12 * s,6 * s,6 * s },
			ivory, ivory, 3 * s, 0);

		DibuixaText(chess ? L"PROTEGEIX EL REI" :
			(football ? L"EVITA LA FALTA" : L"VIGILA LES FALTES"),
			ax, art.y + art.h - 36 * s, Px(10 * s, 1), true, gold, 1);
	}

	// Peu de la il·lustracio.
	Pla(art.x + 18 * s, art.y + art.h - 64 * s,
		art.w - 36 * s, 1 * s, edge);

	DibuixaText(
		page == 1 ? L"OBJECTIU DEL JOC" :
		(page == 2 ? L"COM FER LA JUGADA" :
			(page == 3 ? L"COM ACONSEGUIR PUNTS" : L"EVITA LES PENALITZACIONS")),
		ax, art.y + art.h - 48 * s, Px(9 * s, 1), true, muted, 1);

	const float tx = art.x + art.w + 16 * s;
	const float tw = body.x + body.w - 14 * s - tx;
	auto ruleCard = [&](float y, int number, const wchar_t* heading, const wchar_t* line1, const wchar_t* line2) {
		Rect r = { tx,y,tw,94 * s };
		RectArrodonit(Rect{ r.x,r.y + 3 * s,r.w,r.h }, deep, deep, 11 * s, 0);
		RectArrodonit(r, card2, edge, 11 * s, 0.8 * s);
		RectArrodonit(Rect{ r.x + 12 * s,r.y + 15 * s,30 * s,30 * s }, gold, gold, 9 * s, 0);
		wchar_t n[3] = { (wchar_t)(L'0' + number),0,0 };
		DibuixaText(n, r.x + 27 * s, r.y + 30 * s, Px(14 * s, 1), true, deep, 1);
		DibuixaText(heading, r.x + 53 * s, r.y + 29 * s, Px(13 * s, 1), true, gold, 0);
		DibuixaText(line1, r.x + 14 * s, r.y + 58 * s, Px(12 * s, 1), false, ivory, 0);
		if (line2 && line2[0]) DibuixaText(line2, r.x + 14 * s, r.y + 77 * s, Px(12 * s, 1), false, muted, 0);
		};

	if (chess) {
		if (page == 1) {
			ruleCard(body.y + 14 * s, 1, L"OBJECTIU", L"Emboca el rei rival amb un tir legal.", L"");
			ruleCard(body.y + 121 * s, 2, L"PROTECCIÓ", L"El rei queda protegit fins que el seu", L"equip perd dues peces.");
			ruleCard(body.y + 228 * s, 3, L"CONSELL", L"Busca un contacte net abans de tirar.", L"Una falta pot decidir la partida.");
		}
		else if (page == 2) {
			ruleCard(body.y + 14 * s, 1, L"PEÓ", L"És una peça lleugera.", L"");
			ruleCard(body.y + 121 * s, 2, L"TORRE I ALFIL", L"La torre és pesada; l'alfil llisca.", L"");
			ruleCard(body.y + 228 * s, 3, L"CAVALL", L"Rebota quan col·lideix amb altres peces.", L"");
		}
		else if (page == 3) {
			ruleCard(body.y + 14 * s, 1, L"DAMA", L"Embotar-la suma 3 punts.", L"");
			ruleCard(body.y + 121 * s, 2, L"TORRE", L"Embotar-la suma 2 punts.", L"");
			ruleCard(body.y + 228 * s, 3, L"ALTRES PECES", L"Peó, alfil i cavall: 1 punt.", L"Màxim de 4 tirs per torn.");
		}
		else {
			ruleCard(body.y + 14 * s, 1, L"ÉS FALTA SI...", L"Emboques la blanca o toques primer", L"una peça del teu equip.");
			ruleCard(body.y + 121 * s, 2, L"PENALITZACIÓ", L"El rival rep la blanca en mà i té", L"dos tirs.");
			ruleCard(body.y + 228 * s, 3, L"DERROTA", L"Si emboces el teu rei o el rival amb falta.", L"");
		}
	}
	else if (football) {
		if (page == 1) {
			ruleCard(body.y + 14 * s, 1, L"OBJECTIU", L"Marca cinc gols a la porteria rival.", L"");
			ruleCard(body.y + 121 * s, 2, L"ELS EQUIPS", L"Jugador 1 a l'esquerra i jugador 2 a la dreta.", L"");
			ruleCard(body.y + 228 * s, 3, L"QUI MARCA?", L"Només la pilota blanca i negra", L"pot entrar a porteria.");
		}
		else if (page == 2) {
			ruleCard(body.y + 14 * s, 1, L"SELECCIONA", L"Clica una fitxa del teu equip.", L"");
			ruleCard(body.y + 121 * s, 2, L"CANVIA DE JUGADOR", L"Fletxes amunt/avall o Q/E.", L"");
			ruleCard(body.y + 228 * s, 3, L"APUNTA", L"Ratolí o A/D per orientar el tac.", L"");
		}
		else if (page == 3) {
			ruleCard(body.y + 14 * s, 1, L"CARREGA", L"Mantén ESPAI o clica i arrossega.", L"");
			ruleCard(body.y + 121 * s, 2, L"DISPARA", L"Deixa anar per executar el tir.", L"");
			ruleCard(body.y + 228 * s, 3, L"CANVI DE TORN", L"Després de cada tir juga el rival.", L"El gol reinicia la formació.");
		}
		else {
			ruleCard(body.y + 14 * s, 1, L"CÀMERA DE TIR", L"Prem 1 per veure la jugada des del tac.", L"");
			ruleCard(body.y + 121 * s, 2, L"VISTA SUPERIOR", L"Prem 2 per veure tot el camp.", L"");
			ruleCard(body.y + 228 * s, 3, L"ALTRES ACCIONS", L"R reinicia · ESC obre la pausa.", L"");
		}
	}
	else {
		if (page == 1) {
			ruleCard(body.y + 14 * s, 1, L"OBJECTIU", L"Emboca les boles del teu grup i", L"acaba amb la negra (8), que no té grup.");
			ruleCard(body.y + 121 * s, 2, L"LLISES", L"Boles de l'1 al 7.", L"");
			ruleCard(body.y + 228 * s, 3, L"RATLLADES", L"Boles del 9 al 15.", L"");
		}
		else if (page == 2) {
			ruleCard(body.y + 14 * s, 1, L"CONTINUES", L"Si emboces legalment una bola", L"del teu grup.");
			ruleCard(body.y + 121 * s, 2, L"CANVIA EL TORN", L"Si no emboces cap bola del teu grup.", L"");
			ruleCard(body.y + 228 * s, 3, L"FINAL", L"Quan no en queden, emboca la negra", L"a la tronera marcada en daurat.");
		}
		else if (page == 3) {
			ruleCard(body.y + 14 * s, 1, L"BLANCA A LA TRONERA", L"Si la blanca cau dins una tronera.", L"El rival té dos tirs després d'una falta.");
			ruleCard(body.y + 121 * s, 2, L"CONTACTE IL·LEGAL", L"No toques cap bola o toques primer", L"el grup rival o la negra abans d'hora.");
			ruleCard(body.y + 228 * s, 3, L"SENSE BANDA", L"Cap bola cau ni arriba a tocar banda.", L"");
		}
		else {
			ruleCard(body.y + 14 * s, 1, L"RECOL·LOCA", L"Si emboces la blanca: el rival la mou a la", L"línia de tir (ratolí o I/K). ENTER confirma.");
			ruleCard(body.y + 121 * s, 2, L"BOLA NEGRA", L"Cantonada oposada a l'última bola pròpia.", L"Si era central, segueix la marca daurada.");
			ruleCard(body.y + 228 * s, 3, L"PARTIDA PERDUDA", L"Negra prematura, amb falta o mal embocada.", L"Durant la partida: H obre la guia; ESC la tanca.");
		}
	}

	} // pages 1-4

	// Footer with page status and clean button row.
	Pla(p.x + 32 * s, p.y + 530 * s, p.w - 64 * s, 1 * s, edge);
	DibuixaText(L"GUIA  /  " + std::to_wstring(page) + L" DE 5", p.x + 38 * s, p.y + 555 * s, Px(11 * s, 1), true, muted, 0);
	DibuixaBoto(d.boto[0], L"←", m_anim[0], s);
	DibuixaBoto(d.boto[1], page < 5 ? L"SEG\u00dcENT  \u2192" : L"TORNAR", m_anim[1], s);
	DibuixaBoto(d.boto[2], L"TANCAR GUIA", m_anim[2], s);
}

void CMenuBillar::DibuixaPausa(const Disseny& d)
{
	const float s = d.s;
	const Rect& p = d.panell;
	RectArrodonit(p, COLOR_PANELL, COLOR_VORA_PANELL, 20.0f * s, 2.0f * s);
	DibuixaText(L"PARTIDA EN PAUSA", d.w * 0.5f, p.y + 53.0f * s, Px(37.0f, s), true, COLOR_DAURAT, 1);
	for (int i = 0; i < d.nBotons; ++i) DibuixaBoto(d.boto[i], ETIQUETES_PAUSA[i], m_anim[i], s);
}

void CMenuBillar::DibuixaVictoria(const Disseny& d)
{
	const float s = d.s;
	if (m_finalEscacs != 0) {
		const float t = (std::min)(4.0f, (GetTickCount64() - m_iniciVictoriaEscacs) / 1000.0f);
		const float negre[4] = { .025f,.032f,.05f,.91f };
		const float orClar[4] = { 1.0f,.84f,.37f,1.0f };
		const float ombra[4] = { .02f,.02f,.035f,1.0f };
		Pla(0, 0, d.w, d.h, negre);
		for (int k = 0; k < 220; ++k) {
			float u = t - .005f * (k % 70); if (u < 0.0f) continue;
			float px = d.w * float((k * 137 + 59) % 997) / 997.f + std::sin(k * 2.39f + u * 3.f) * d.w * .025f;
			float py = -d.h * .08f + d.h * (.16f + .20f * (k % 17) / 16.f) * u + d.h * .055f * u * u;
			if (py > d.h || px<0 || px>d.w) continue;
			const float color[4] = { k % 3 == 0 ? .98f : 1.f,k % 3 == 0 ? .96f : .76f,k % 3 == 0 ? .86f : .25f,(std::min)(1.0f,(4.0f - t) / .8f) };
			Pla(px, py, (5.f + k % 8) * s * (.35f + .65f * std::abs(std::cos(k + u * 8.f))), (8.f + k % 12) * s, color);
		}
		const int font = (std::max)(16, (int)(std::min)(d.w * .095f, d.h * .16f));
		const float y = (std::max)(font * .95f, d.boto[0].y - 108.f * s);
		const wchar_t* titol = m_finalEscacs == 1 ? L"ESCAC I MAT!" : L"PARTIDA DECIDIDA";
		DibuixaText(titol, d.w * .5f + 4 * s, y + 6 * s, font, true, ombra, 1);
		DibuixaText(titol, d.w * .5f, y, font, true, orClar, 1);
		DibuixaText(m_guanyador == 1 ? L"VICTORIA DE LES BLANQUES" : L"VICTORIA DE LES NEGRES", d.w * .5f, d.boto[0].y - 36 * s, Px(25, s), true, COLOR_BLANC, 1);
		for (int i = 0; i < 2; ++i) DibuixaBoto(d.boto[i], ETIQUETES_FINAL[i], m_anim[i], s);
		return;
	}
	const Rect& p = d.panell;
	RectArrodonit(p, COLOR_PANELL, COLOR_VORA_PANELL, 20.0f * s, 2.0f * s);
	DibuixaText(L"CAMPIONS DEL TAPET", d.w * 0.5f, p.y + 49.0f * s, Px(36.0f, s), true, COLOR_DAURAT, 1);
	Pla(p.x + 75.0f * s, p.y + 81.0f * s, p.w - 150.0f * s, 2.0f * s, COLOR_LINIA);
	const std::wstring text = m_guanyador == 3 ? L"EMPAT" : L"VICT\u00d2RIA DEL JUGADOR " + std::to_wstring(m_guanyador);
	DibuixaText(text, d.w * 0.5f, p.y + 106.0f * s, Px(30.0f, s), true, COLOR_BLANC, 1);
	DibuixaText(L"UNA PARTIDA PER RECORDAR", d.w * 0.5f, p.y + 145.0f * s, Px(17.0f, s), false, COLOR_DAURAT, 1);
	for (int i = 0; i < 2; ++i) DibuixaBoto(d.boto[i], ETIQUETES_FINAL[i], m_anim[i], s);
}

//dibuix perfil
// VGI_PERFIL_LOCAL_V516: les fotos i l'historial no formen part del repositori.
namespace {
	std::wstring RutaPerfilLocal(const wchar_t* nom)
	{
		wchar_t carpeta[32768];
		DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", carpeta, 32768);
		if (!n || n >= 32768) return L"";
		std::wstring ruta = std::wstring(carpeta) + L"\\VGI_Billiards";
		if (!CreateDirectoryW(ruta.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) return L"";
		return ruta + L"\\" + nom;
	}
	const wchar_t* NomFotoLocal(int i) { return i == 0 ? L"foto_j1.rgba" : L"foto_j2.rgba"; }
	constexpr UINT MIDA_FOTO = 256;
	constexpr UINT BYTES_FOTO = MIDA_FOTO * MIDA_FOTO * 4;
	// WIC: retall centrat i reduccio a 256x256. El fitxer original no es modifica.
	bool DecodificaFotoPerfil(const std::wstring& ruta, std::vector<BYTE>& pixels)
	{
		WIN32_FILE_ATTRIBUTE_DATA dades{};
		if (!GetFileAttributesExW(ruta.c_str(), GetFileExInfoStandard, &dades) ||
			(dades.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || dades.nFileSizeHigh ||
			dades.nFileSizeLow > 50u * 1024u * 1024u) return false;
		HRESULT co = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
		if (FAILED(co) && co != RPC_E_CHANGED_MODE) return false;
		IWICImagingFactory* factory = nullptr;
		IWICBitmapDecoder* decoder = nullptr;
		IWICBitmapFrameDecode* frame = nullptr;
		IWICBitmapClipper* clip = nullptr;
		IWICBitmapScaler* scaler = nullptr;
		IWICFormatConverter* converter = nullptr;
		bool ok = false;
		UINT w = 0, h = 0;
		if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))) &&
			SUCCEEDED(factory->CreateDecoderFromFilename(ruta.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &decoder)) &&
			SUCCEEDED(decoder->GetFrame(0, &frame)) && SUCCEEDED(frame->GetSize(&w, &h)) &&
			w > 0 && h > 0 && w <= 12000 && h <= 12000 &&
			(unsigned long long)w * h <= 50000000ULL) {
			const UINT costat = (std::min)(w, h);
			WICRect r = { (INT)((w - costat) / 2), (INT)((h - costat) / 2), (INT)costat, (INT)costat };
			if (SUCCEEDED(factory->CreateBitmapClipper(&clip)) && SUCCEEDED(clip->Initialize(frame, &r)) &&
				SUCCEEDED(factory->CreateBitmapScaler(&scaler)) && SUCCEEDED(scaler->Initialize(clip, MIDA_FOTO, MIDA_FOTO, WICBitmapInterpolationModeFant)) &&
				SUCCEEDED(factory->CreateFormatConverter(&converter)) &&
				SUCCEEDED(converter->Initialize(scaler, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom))) {
				pixels.resize(BYTES_FOTO);
				ok = SUCCEEDED(converter->CopyPixels(nullptr, MIDA_FOTO * 4, BYTES_FOTO, pixels.data()));
			}
		}
		if (converter) converter->Release();
		if (scaler) scaler->Release();
		if (clip) clip->Release();
		if (frame) frame->Release();
		if (decoder) decoder->Release();
		if (factory) factory->Release();
		if (SUCCEEDED(co)) CoUninitialize();
		return ok;
	}
}

bool CMenuBillar::DesaFotoPerfil(const std::wstring& ruta)
{
	std::vector<BYTE> pixels;
	if (!DecodificaFotoPerfil(ruta, pixels)) return false;
	const std::wstring desti = RutaPerfilLocal(NomFotoLocal(m_perfilActiu));
	if (desti.empty()) return false;
	const std::wstring temp = desti + L".tmp";
	std::ofstream out(temp.c_str(), std::ios::binary | std::ios::trunc);
	if (!out) return false;
	out.write(reinterpret_cast<const char*>(pixels.data()), BYTES_FOTO);
	out.close();
	if (!out || !MoveFileExW(temp.c_str(), desti.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
		DeleteFileW(temp.c_str()); return false;
	}
	// La textura es renovara al proxim Dibuixa(), amb el context GL actiu.
	m_fotoProvada[m_perfilActiu] = false;
	return true;
}

GLuint CMenuBillar::ObteFotoPerfil()
{
	const int i = m_perfilActiu;
	if (m_fotoProvada[i]) return m_fotosPerfil[i];
	m_fotoProvada[i] = true;
	if (m_fotosPerfil[i]) { glDeleteTextures(1, &m_fotosPerfil[i]); m_fotosPerfil[i] = 0; }
	const std::wstring ruta = RutaPerfilLocal(NomFotoLocal(i));
	if (ruta.empty()) return 0;
	std::ifstream in(ruta.c_str(), std::ios::binary);
	std::vector<BYTE> pixels(BYTES_FOTO);
	if (!in.read(reinterpret_cast<char*>(pixels.data()), BYTES_FOTO)) return 0;
	glGenTextures(1, &m_fotosPerfil[i]);
	glBindTexture(GL_TEXTURE_2D, m_fotosPerfil[i]);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, MIDA_FOTO, MIDA_FOTO, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
	glBindTexture(GL_TEXTURE_2D, 0);
	return m_fotosPerfil[i];
}

void CMenuBillar::CarregaHistorial()
{
	if (m_histCarregat) return;
	m_histCarregat = true;
	const std::wstring ruta = RutaPerfilLocal(L"partides_v1.txt");
	if (ruta.empty()) { m_histError = true; return; }
	std::ifstream in(ruta.c_str());
	std::string linia;
	while (std::getline(in, linia)) {
		std::istringstream fila(linia);
		ResultatPerfil r{};
		if (fila >> r.data >> r.hora >> r.mode >> r.guanyador >> r.segons >> r.gols1 >> r.gols2) {
			if (r.mode >= 0 && r.mode <= 2 && r.guanyador >= 1 && r.guanyador <= 3 && r.segons >= 0)
				m_historial.push_back(r);
		}
	}
}

void CMenuBillar::RegistraResultat(int mode, int guanyador, int segons, int gols1, int gols2)
{
	if (guanyador < 1 || guanyador > 3 || mode < 0 || mode > 2) return;
	CarregaHistorial();
	SYSTEMTIME ara{}; GetLocalTime(&ara);
	ResultatPerfil r{ ara.wYear * 10000 + ara.wMonth * 100 + ara.wDay,
		ara.wHour * 100 + ara.wMinute,mode,guanyador,(std::max)(0,segons),gols1,gols2 };
	const std::wstring ruta = RutaPerfilLocal(L"partides_v1.txt");
	if (ruta.empty()) { m_histError = true; return; }
	std::ofstream out(ruta.c_str(), std::ios::app);
	if (!out) { m_histError = true; return; }
	out << r.data << ' ' << r.hora << ' ' << r.mode << ' ' << r.guanyador << ' ' << r.segons << ' ' << r.gols1 << ' ' << r.gols2 << '\n';
	out.close();
	if (!out) { m_histError = true; return; }
	m_historial.push_back(r);
	m_paginaPerfil = 0;
}

void CMenuBillar::DibuixaPerfil(const Disseny& d)
{
	// VGI_PERFIL_V517: perfil de joc, amb resum i activitat recent.
	CarregaHistorial();
	const float s = d.s;
	const Rect& p = d.panell;
	const int jugador = m_perfilActiu + 1;
	const int total = (int)m_historial.size();
	int wins = 0, losses = 0, draws = 0, segons = 0;
	for (const auto& r : m_historial) {
		if (r.guanyador == jugador) ++wins;
		else if (r.guanyador == 3) ++draws;
		else ++losses;
		segons += r.segons;
	}
	const int pagines = (std::max)(1, (total + 4) / 5);
	m_paginaPerfil = (std::max)(0, (std::min)(m_paginaPerfil, pagines - 1));
	const int percent = total ? (int)(100.0 * wins / total + 0.5) : 0;
	const float fons[4] = { 0.025f,0.055f,0.05f,0.98f };
	const float card[4] = { 0.055f,0.115f,0.105f,1 };
	const float row[4] = { 0.045f,0.09f,0.085f,1 };
	const float vora[4] = { 0.16f,0.25f,0.22f,1 };
	const float verd[4] = { 0.43f,0.86f,0.57f,1 };
	const float vermell[4] = { 0.95f,0.51f,0.48f,1 };
	const float bgWin[4] = { 0.09f,0.22f,0.15f,1 };
	const float bgLoss[4] = { 0.24f,0.105f,0.10f,1 };
	const float bgDraw[4] = { 0.15f,0.17f,0.15f,1 };
	auto txt = [&](const std::wstring& t, float x, float y, float px, bool bold, const float* color, int align = 0) {
		DibuixaText(t, p.x + x * s, p.y + y * s, Px(px, s), bold, color, align);
		};
	auto panel = [&](float x, float y, float w, float h, const float* fill, const float* border, float radius = 10) {
		RectArrodonit(Rect{ p.x + x * s,p.y + y * s,w * s,h * s }, fill, border, radius * s, 1 * s);
		};
	RectArrodonit(p, fons, COLOR_VORA_PANELL, 18 * s, 1.5f * s);
	txt(L"PERFIL", 36, 29, 25, true, COLOR_BLANC);
	txt(L"BILLIARDS ARENA", 964, 29, 14, true, COLOR_DAURAT, 2);
	Pla(p.x + 36 * s, p.y + 51 * s, 928 * s, 1 * s, vora);

	// Capcalera: avatar, identitat i accions de perfil.
	panel(36, 65, 928, 93, card, vora, 12);
	panel(49, 75, 72, 72, COLOR_BOTO, COLOR_VORA_BOTO, 9);
	const GLuint tex = ObteFotoPerfil();
	if (tex) DibuixaImatge(Rect{ p.x + 52 * s,p.y + 78 * s,66 * s,66 * s }, tex);
	else txt(L"J" + std::to_wstring(jugador), 85, 111, 30, true, COLOR_DAURAT, 1);
	txt(L"Jugador " + std::to_wstring(jugador), 139, 92, 29, true, COLOR_BLANC);
	txt(L"Perfil local  /  " + std::to_wstring(total) + L" partides", 139, 127, 15, false, COLOR_GRIS);
	DibuixaBoto(d.boto[0], L"EDITAR FOTO", m_anim[0], s);
	DibuixaBoto(d.boto[1], jugador == 1 ? L"JUGADOR 2" : L"JUGADOR 1", m_anim[1], s);

	// Quatre targetes, amb nombres grans i una jerarquia visual clara.
	const wchar_t* labels[] = { L"PARTIDES",L"VICT\u00d2RIES",L"DERROTES",L"% VICT\u00d2RIES" };
	const std::wstring values[] = { std::to_wstring(total),std::to_wstring(wins),std::to_wstring(losses),total ? std::to_wstring(percent) + L"%" : L"--" };
	const float* tints[] = { COLOR_BLANC,verd,vermell,COLOR_DAURAT };
	for (int i = 0; i < 4; ++i) {
		const float x = 36 + i * 236.0f;
		panel(x, 175, 220, 93, card, vora);
		txt(labels[i], x + 16, 195, 14, true, COLOR_GRIS);
		txt(values[i], x + 16, 232, 34, true, tints[i]);
	}
	// Barra de resultats: proporcional, sense inventar dades quan no hi ha partides.
	panel(36, 280, 928, 42, row, vora, 8);
	txt(L"Temps mitj\u00e0  " + FormatTempsMitja(segons, total), 51, 301, 15, false, COLOR_GRIS);
	txt(L"Empats: " + std::to_wstring(draws), 340, 301, 15, false, COLOR_GRIS);
	const float bx = 530, bw = 416;
	panel(bx, 294, bw, 14, bgDraw, bgDraw, 5);
	if (total) {
		const float ww = bw * wins / total, lw = bw * losses / total, dw = bw * draws / total;
		if (ww > 0) Pla(p.x + bx * s, p.y + 294 * s, ww * s, 14 * s, verd);
		if (lw > 0) Pla(p.x + (bx + ww) * s, p.y + 294 * s, lw * s, 14 * s, vermell);
		if (dw > 0) Pla(p.x + (bx + ww + lw) * s, p.y + 294 * s, dw * s, 14 * s, COLOR_GRIS);
	}

	txt(L"Activitat recent", 36, 349, 24, true, COLOR_BLANC);
	txt(L"P\u00e0gina " + std::to_wstring(m_paginaPerfil + 1) + L" de " + std::to_wstring(pagines), 964, 349, 15, false, COLOR_GRIS, 2);
	if (!total) {
		panel(36, 371, 928, 223, row, vora, 12);
		txt(L"Encara no hi ha partides", 500, 446, 26, true, COLOR_BLANC, 1);
		txt(L"Acaba una partida per veure el resultat aqu\u00ed.", 500, 487, 17, false, COLOR_GRIS, 1);
	}
	const wchar_t* modes[] = { L"Billar cl\u00e0ssic",L"Chess Billiards",L"Football Billiards" };
	const wchar_t* monograma[] = { L"8",L"C",L"F" };
	for (int j = 0; j < 5; ++j) {
		const int idx = total - 1 - m_paginaPerfil * 5 - j;
		if (idx < 0) break;
		const auto& r = m_historial[idx];
		const float y = 371 + 46 * j;
		panel(36, y, 928, 41, row, vora, 7);
		panel(45, y + 5, 31, 31, card, vora, 6);
		txt(monograma[r.mode], 60.5f, y + 20.5f, 18, true, COLOR_DAURAT, 1);
		txt(modes[r.mode], 89, y + 20.5f, 17, true, COLOR_BLANC);
		wchar_t data[40];
		swprintf_s(data, L"%02d/%02d/%04d  %02d:%02d", r.data % 100, (r.data / 100) % 100, r.data / 10000, r.hora / 100, r.hora % 100);
		txt(data, 370, y + 20.5f, 15, false, COLOR_GRIS);
		if (r.mode == 2 && r.gols1 >= 0 && r.gols2 >= 0)
			txt(std::to_wstring(r.gols1) + L" - " + std::to_wstring(r.gols2), 650, y + 20.5f, 17, true, COLOR_BLANC, 1);
		txt(FormatTempsMitja(r.segons, 1), 755, y + 20.5f, 15, false, COLOR_GRIS, 2);
		const bool empat = r.guanyador == 3, victoria = r.guanyador == jugador;
		const float* tint = empat ? COLOR_GRIS : victoria ? verd : vermell;
		const float* fill = empat ? bgDraw : victoria ? bgWin : bgLoss;
		panel(785, y + 6, 164, 29, fill, fill, 8);
		txt(empat ? L"EMPAT" : victoria ? L"VICT\u00d2RIA" : L"DERROTA", 867, y + 20.5f, 15, true, tint, 1);
	}
	if (m_histError) txt(L"No s'ha pogut desar alguna partida.", 36, 605, 12, false, vermell);
	DibuixaBoto(d.boto[2], L"ANTERIOR", m_anim[2], s);
	DibuixaBoto(d.boto[3], L"SEG\u00dcENT", m_anim[3], s);
	txt(L"Historial local", 500, 637, 14, false, COLOR_GRIS, 1);
	DibuixaBoto(d.boto[4], L"TORNAR", m_anim[4], s);
}

bool CMenuBillar::BotoPausa(int x, int y, int w, int h) const
{
	Disseny d;
	CalculaDisseny(w, h, d);

	const float anchoBoton = 108.0f * d.s;
	const float altoBoton = 42.0f * d.s;
	const float margen = 15.0f * d.s;
	const float altoMenuInferior = 90.0f * d.s;

	const Rect r{
		d.w - 124.0f * d.s,
		d.h - altoMenuInferior - altoBoton - margen,
		anchoBoton,
		altoBoton
	};

	return r.Conte((float)x, (float)y);
}

void CMenuBillar::DibuixaHUDIntern(const Disseny& d, const HUDInfo& info)
{
	if (info.futbol) {
		const float s = d.s;
        const auto& eq1 = EquipacionsFutbol::obte(info.equipFutbol[0]);
        const auto& eq2 = EquipacionsFutbol::obte(info.equipFutbol[1]);
        const float blau[4] = { eq1.principal[0]*0.36f,eq1.principal[1]*0.36f,eq1.principal[2]*0.36f,0.97f };
        const float vermell[4] = { eq2.principal[0]*0.36f,eq2.principal[1]*0.36f,eq2.principal[2]*0.36f,0.97f };
		const float fosc[4] = { 0.045f,0.07f,0.12f,0.94f };
		const float ample = (std::min)(490.f * s, d.w - 280.f * s);
		const Rect panell{ (d.w - ample) * 0.5f,12.f * s,ample,92.f * s };
		const std::wstring textoCamaras =L"CÀMERES DISPONIBLES  (1: TIR    2: SUPERIOR)";
		RectArrodonit(panell, fosc, COLOR_DAURAT, 12.f * s, 1.5f * s);
		RectArrodonit(Rect{ panell.x + 8 * s,panell.y + 8 * s,ample * .29f,76 * s }, blau, info.jugadorFutbol == 1 ? COLOR_DAURAT : COLOR_VORA_PANELL, 8 * s, 2 * s);
		RectArrodonit(Rect{ panell.x + ample * .71f - 8 * s,panell.y + 8 * s,ample * .29f,76 * s }, vermell, info.jugadorFutbol == 2 ? COLOR_DAURAT : COLOR_VORA_PANELL, 8 * s, 2 * s);
		DibuixaText(eq1.nom, panell.x + ample * .155f, panell.y + 24 * s, Px(15, s), true, COLOR_BLANC, 1);
		DibuixaText(eq2.nom, panell.x + ample * .845f, panell.y + 24 * s, Px(15, s), true, COLOR_BLANC, 1);
		DibuixaText(std::to_wstring(info.punts1), panell.x + ample * .155f, panell.y + 55 * s, Px(38, s), true, COLOR_BLANC, 1);
		DibuixaText(std::to_wstring(info.punts2), panell.x + ample * .845f, panell.y + 55 * s, Px(38, s), true, COLOR_BLANC, 1);
		DibuixaText(L"FOOTBALL", d.w * .5f, panell.y + 30 * s, Px(20, s), true, COLOR_DAURAT, 1);
		DibuixaText(L"A 5 GOLS", d.w * .5f, panell.y + 61 * s, Px(14, s), false, COLOR_BLANC, 1);
		//DibuixaText(textoCamaras,d.w * 0.5f,d.h - 30.0f,18,false,COLOR_GRIS,1);
		// VGI_GOL_EPIC_V53: la celebracio es dibuixa per damunt del HUD.
		const Rect pausa{
			d.w - 124.f * s,
			d.h - 128.f * s,
			108.f * s,
			42.f * s
		};
		const float fonsPausa[4] = { 0.025f,0.075f,0.060f,0.97f };
		RectArrodonit(pausa, fonsPausa, COLOR_DAURAT, 12 * s, 1.8f * s);
		Pla(pausa.x + 13 * s, pausa.y + 12 * s, 4 * s, 18 * s, COLOR_DAURAT);
		Pla(pausa.x + 21 * s, pausa.y + 12 * s, 4 * s, 18 * s, COLOR_DAURAT);
		DibuixaText(L"PAUSA", pausa.x + 70 * s, pausa.y + pausa.h * .5f, Px(14, s), true, COLOR_BLANC, 1);
		// VGI_FUTBOL_HUD_08: same shot-power footer as classic and chess.
		const float marge = 16.0f * s;
		const float voraFosca[4] = { 0.17f, 0.24f, 0.21f, 1.0f };
		const float yPeu = d.h - 71.0f * s;
		const Rect peu{ marge, yPeu, d.w - 2.0f * marge, 56.0f * s };
		RectArrodonit(peu, COLOR_BARRA, voraFosca, 10.0f * s, 1.0f * s);
		DibuixaText(L"FOR\u00c7A", peu.x + 19.0f * s, yPeu + 19.0f * s, Px(16.0f, s), true, COLOR_GRIS, 0);
		const float ampladaBarra = (std::max)(110.0f * s, peu.w * 0.41f);
		const float xBarra = peu.x + 100.0f * s;
		const float fraccio = (std::max)(0.0f, (std::min)(1.0f, info.forca));
		Pla(xBarra, yPeu + 14.0f * s, ampladaBarra, 12.0f * s, voraFosca);
		// Degradat verd -> groc -> taronja -> vermell, fins a la forca actual.
		for (int k = 0; k < 40; ++k)
		{
			const float t = k / 40.0f;
			const float tram = (std::min)(1.0f / 40.0f, fraccio - t);
			if (tram <= 0.0f) break;
			const float color[4] = { (std::min)(1.0f, 0.12f + 2.0f * t),
				t < 0.5f ? 0.78f + 0.40f * t : 1.0f - 1.80f * (t - 0.5f), 0.09f, 1.0f };
			Pla(xBarra + ampladaBarra * t, yPeu + 14.0f * s, ampladaBarra * tram, 12.0f * s, color);
		}
		const std::wstring textCamera = L"C\u00c0MERES 1: TIR  |  2: SUPERIOR";
		const float xCamera = peu.x + peu.w * 0.61f;
		int pxCamera = Px(13.0f, s);
		const float ampleCamera = (std::max)(1.0f, peu.x + peu.w - 115.0f * s - xCamera);
		while (pxCamera > 1) {
			const Text* mida = ObteText(textCamera, pxCamera, false);
			if (mida == nullptr || static_cast<float>(mida->w) <= ampleCamera) break;
			--pxCamera;
		}
		DibuixaText(textCamera, xCamera, yPeu + 21.0f * s, pxCamera, false, COLOR_BLANC, 0);
		const int minuts = info.segons / 60;
		const int segons = info.segons % 60;
		wchar_t temps[32];
		swprintf_s(temps, 32, L"%02d:%02d", minuts, segons);
		DibuixaText(temps, peu.x + peu.w - 22.0f * s, yPeu + 22.0f * s, Px(19.0f, s), true, COLOR_DAURAT, 2);
		const std::wstring indicacio = std::wstring(L"TORN ") +
			(info.jugadorFutbol == 1 ? eq1.nom : eq2.nom) +
			L" | Q/E O CLIC: FITXA " + std::to_wstring(info.seleccioFutbol) +
			L" | A/D: ANGLE | ESPAI: TIR | H: GUIA";
		int pxIndicacio = Px(13.0f, s);
		const float ampleIndicacio = (std::max)(1.0f, peu.w - 38.0f * s);
		while (pxIndicacio > 1) {
			const Text* mida = ObteText(indicacio, pxIndicacio, false);
			if (mida == nullptr || static_cast<float>(mida->w) <= ampleIndicacio) break;
			--pxIndicacio;
		}
		DibuixaText(indicacio, peu.x + 19.0f * s, yPeu + 43.0f * s, pxIndicacio, false, COLOR_GRIS, 0);
		if (info.golFutbol) {
			const float t = (std::max)(0.0f, 3.2f - info.tempsGolFutbol);
			const float alpha = (std::min)(1.0f, info.tempsGolFutbol / 0.35f);
            const auto& eqGol = info.golFutbol == 1 ? eq1 : eq2;
            const float tint[4] = { eqGol.principal[0]*0.28f,eqGol.principal[1]*0.28f,eqGol.principal[2]*0.28f,0.70f*alpha };
			Pla(0, 0, d.w, d.h, tint);
			// 260 peces de confeti en 2D; trajectories deterministes i gravetat visual.
			const float colors[6][4] = { {1,.78f,.15f,1},{.2f,.7f,1,1},{1,.23f,.27f,1},
				{.95f,.95f,1,1},{.23f,.92f,.63f,1},{.78f,.42f,1,1} };
			for (int k = 0; k < 260; ++k) {
				const float delay = 0.007f * (k % 85);
				const float u = t - delay;
				if (u < 0.0f) continue;
				const float seed = float((k * 137 + 59) % 997) / 997.f;
				const float posX = d.w * seed + std::sin(k * 2.39996323f + u * 2.8f) * d.w * .035f;
				const float posY = -d.h * .08f + d.h * (.19f + .24f * float(k % 19) / 18.f) * u + d.h * .055f * u * u;
				const float y2 = std::fmod(posY + d.h * .08f, d.h * 1.16f) - d.h * .08f;
				const float pw = (7.f + float(k % 9)) * s * (.30f + .70f * std::abs(std::cos(k + u * 7.f)));
				const float ph = (7.f + float(k % 13)) * s;
				const float* c = colors[k % 6];
				const float rgba[4] = { c[0],c[1],c[2],alpha };
				if (posX + pw >= 0 && posX < d.w && y2 + ph >= 0 && y2 < d.h) Pla(posX, y2, pw, ph, rgba);
			}
			// Lletres grans amb ombra i una entrada animada, sense crear textures cada frame.
			const int font = (std::max)(24, (int)(std::min)(d.w * .225f, d.h * .36f));
			const float centreY = d.h * .45f + std::exp(-t * 8.f) * d.h * .10f * std::cos(t * 14.f);
			const float orGol[4] = { 1.0f,.84f,.30f,alpha }, ombraGol[4] = { 0.02f,.02f,.04f,alpha };
			DibuixaText(L"GOOOL!", d.w * .5f + 6 * s, centreY + 9 * s, font, true, ombraGol, 1);
			DibuixaText(L"GOOOL!", d.w * .5f, centreY, font, true, orGol, 1);
			DibuixaText(std::wstring(L"EQUIP ") + eqGol.nom, d.w * .5f, d.h * .71f, Px(34, s), true, COLOR_BLANC, 1);
			DibuixaText(std::to_wstring(info.punts1) + L"  -  " + std::to_wstring(info.punts2), d.w * .5f, d.h * .82f, Px(43, s), true, COLOR_BLANC, 1);
		}
		return;
	}

	const float s = d.s;
	const float marge = 16.0f * s;
	const float separacio = 10.0f * s;
	const float ample = (d.w - marge * 2.0f - separacio) * 0.5f;
	const float alt = 113.0f * s;
	const float actiu[4] = { 0.10f, 0.34f, 0.24f, 0.94f };
	const float voraFosca[4] = { 0.17f, 0.24f, 0.21f, 1.0f };
	for (int j = 1; j <= 2; ++j)
	{
		const bool act = info.jugador == j;
		const Rect r{ marge + (j - 1) * (ample + separacio), marge, ample, alt };
		RectArrodonit(r, act ? actiu : COLOR_BARRA, act ? COLOR_DAURAT : voraFosca, 12.0f * s, act ? 2.0f * s : 1.0f * s);
		DibuixaText(info.escacs ? (j == 1 ? L"BLANQUES" : L"NEGRES") : (j == 1 ? L"JUGADOR 1" : L"JUGADOR 2"), r.x + 20.0f * s, r.y + 23.0f * s, Px(20.0f, s), true, COLOR_BLANC, 0);
		const int grup = j == 1 ? info.grup1 : info.grup2;
		const int restants = j == 1 ? info.restants1 : info.restants2;
		const wchar_t* grupText = grup == 1 ? L"LLISES" : grup == 2 ? L"RATLLADES" : (j == 1 ? L"LLISES (PENDENT)" : L"RATLLADES (PENDENT)");
		DibuixaText(info.escacs ? L"CHESS BILLIARDS" : grupText, r.x + 20.0f * s, r.y + 52.0f * s, Px(16.0f, s), false, COLOR_GRIS, 0);
		DibuixaText(info.escacs ? std::to_wstring(restants) + L" / 7" : (grup == 0 ? std::wstring(L"--") : std::to_wstring(restants) + L" / 7"), r.x + r.w - 20.0f * s, r.y + 37.0f * s, Px(25.0f, s), true, act ? COLOR_DAURAT : COLOR_BLANC, 2);
		const float colors[7][4] = {
			{ 0.95f, 0.75f, 0.12f, 1.0f }, { 0.12f, 0.40f, 0.83f, 1.0f },
			{ 0.84f, 0.16f, 0.16f, 1.0f }, { 0.45f, 0.23f, 0.68f, 1.0f },
			{ 0.94f, 0.43f, 0.11f, 1.0f }, { 0.13f, 0.52f, 0.35f, 1.0f },
			{ 0.53f, 0.18f, 0.15f, 1.0f }
		};
		const float apagada[4] = { 0.25f, 0.30f, 0.27f, 0.75f };
		// Abans d'assignar grups mostrem els dos conjunts, sense assignar-los.
		const int grupMostrat = grup == 0 ? j : grup;
		const int primer = grupMostrat == 2 ? 9 : 1;
		for (int i = 0; i < 7; ++i)
		{
			const int bola = primer + i;
			const Rect cercle{ r.x + (20.0f + i * 30.0f) * s, r.y + 73.0f * s, 22.0f * s, 22.0f * s };
			const bool embocada = info.embocades[bola];
			if (info.escacs)
			{
				// VGI_ESCACS_HUD_11: reuse the existing chess sprites in the HUD.
                static GLuint icones[12] = {};
                const char* fitxers[12] = {
                    "textures/escacs2d_w_p.png", "textures/escacs2d_w_b.png", "textures/escacs2d_w_r.png",
                    "textures/escacs2d_w_n.png", "textures/escacs2d_w_q.png", "textures/escacs2d_w_k.png",
                    "textures/escacs2d_b_p.png", "textures/escacs2d_b_b.png", "textures/escacs2d_b_r.png",
                    "textures/escacs2d_b_n.png", "textures/escacs2d_b_q.png", "textures/escacs2d_b_k.png" };
                const int inici = j == 1 ? 1 : 9;
                const bool capturada = info.embocades[inici + i];
                int baixes = 0;
                for (int k = 0; k < 7; ++k) if (k != 5 && info.embocades[inici + k]) ++baixes;
                const bool protegit = i == 5 && baixes < 2 && !capturada;
                const int idx = (j == 1 ? 0 : 6) + (i == 6 ? 0 : i);
                if (!icones[idx]) {
                    const GLint id = loadIMA_SOIL(fitxers[idx]);
                    if (id > 0) icones[idx] = (GLuint)id;
                }
                const Rect marc{ cercle.x - 3*s, cercle.y - 3*s, 28*s, 28*s };
                RectArrodonit(marc, capturada ? apagada : COLOR_PANELL, protegit ? COLOR_DAURAT : voraFosca, 5*s, protegit ? 2*s : 1*s);
                if (icones[idx]) DibuixaImatge(marc, icones[idx]);
                else {
                    const wchar_t* noms[7] = { L"P", L"A", L"T", L"C", L"D", L"R", L"P" };
                    DibuixaText(noms[i], cercle.x + cercle.w*.5f, cercle.y + cercle.h*.5f, Px(13,s), true, COLOR_BLANC, 1);
                }
                if (capturada) {
                    const float vermell[4] = { 1.0f, .32f, .32f, 1.0f };
                    DibuixaText(L"X", marc.x + marc.w*.5f, marc.y + marc.h*.5f, Px(22,s), true, vermell, 1);
                }
			}
			else
			{
				const bool ratllada = grupMostrat == 2;
				const float blancBola[4] = { 0.95f,0.94f,0.88f,1.0f };
				const float tinta[4] = { 0.07f,0.08f,0.07f,1.0f };
				RectArrodonit(cercle, ratllada ? blancBola : colors[i], embocada ? COLOR_DAURAT : voraFosca, 11.0f * s, 1.0f * s);
				if (ratllada)
				{
					const Rect franja{ cercle.x + 1.5f * s,cercle.y + 6.0f * s,cercle.w - 3.0f * s,10.0f * s };
					RectArrodonit(franja, colors[i], colors[i], 4.0f * s, 0.0f);
				}
				const Rect num{ cercle.x + 5.0f * s,cercle.y + 5.0f * s,12.0f * s,12.0f * s };
				RectArrodonit(num, blancBola, blancBola, 6.0f * s, 0.0f);
				DibuixaText(std::to_wstring(bola), cercle.x + cercle.w * 0.5f, cercle.y + cercle.h * 0.5f, Px(10.0f, s), true, tinta, 1);
				if (embocada)
				{
					// Marca sota la bola: conserva numero, color i franja.
					const float fet[4] = { 0.35f,0.95f,0.57f,1.0f };
					Pla(cercle.x + 3.0f * s, cercle.y + cercle.h + 3.0f * s, 16.0f * s, 3.0f * s, fet);
				}
			}
		}
	}
	if (!info.missatge.empty())
	{
		const float ampleAvis = (std::min)(680.0f * s, d.w - 40.0f * s);
		const Rect avis{ (d.w - ampleAvis) * 0.5f, 128.0f * s, ampleAvis, 59.0f * s };
		const float vermell[4] = { 0.36f, 0.09f, 0.09f, 0.95f };
		const bool capturaReial = info.escacs && !info.missatgeFalta &&
			(info.missatge.find(L"CAPTURA: ") == 0 || info.missatge.find(L": +") != std::wstring::npos);
		const float brillant = .75f + .25f * std::sin(info.tempsAvisEscacs * 9.f);
		const float orPols[4] = { 1.f,.78f,.24f,brillant };
		if (capturaReial) {
			for (int k = 0; k < 18; ++k) {
				const float a = k * 6.2831853f / 18.f;
				const float x = avis.x + avis.w * .5f + std::cos(a) * (avis.w * .48f + 12 * s);
				const float y = avis.y + avis.h * .5f + std::sin(a) * (avis.h * .55f + 8 * s);
				Pla(x, y, 5 * s, 5 * s, orPols);
			}
		}
		RectArrodonit(avis, info.missatgeFalta ? vermell : COLOR_PANELL, capturaReial ? orPols : COLOR_DAURAT, 12.0f * s, capturaReial ? 3.5f * s : 2.0f * s);
		DibuixaText(info.missatge, d.w * 0.5f, avis.y + 30.0f * s,
			Px(20.0f, s), true, COLOR_BLANC, 1);
	}
	const float yPeu = d.h - 71.0f * s;
	const Rect peu{ marge, yPeu, d.w - 2.0f * marge, 56.0f * s };
	RectArrodonit(peu, COLOR_BARRA, voraFosca, 10.0f * s, 1.0f * s);
	DibuixaText(L"FORÇA", peu.x + 19.0f * s, yPeu + 19.0f * s, Px(16.0f, s), true, COLOR_GRIS, 0);
	const float ampladaBarra = (std::max)(110.0f * s, peu.w * 0.41f);
	const float xBarra = peu.x + 100.0f * s;
	const float fraccio = (std::max)(0.0f, (std::min)(1.0f, info.forca));
	Pla(xBarra, yPeu + 14.0f * s, ampladaBarra, 12.0f * s, voraFosca);
	// Degradat verd -> groc -> taronja -> vermell, fins a la forca actual.
	for (int k = 0; k < 40; ++k)
	{
		const float t = k / 40.0f;
		const float tram = (std::min)(1.0f / 40.0f, fraccio - t);
		if (tram <= 0.0f) break;
		const float color[4] = { (std::min)(1.0f, 0.12f + 2.0f * t),
			t < 0.5f ? 0.78f + 0.40f * t : 1.0f - 1.80f * (t - 0.5f), 0.09f, 1.0f };
		Pla(xBarra + ampladaBarra * t, yPeu + 14.0f * s, ampladaBarra * tram, 12.0f * s, color);
	}
	DibuixaText(L"CÀMERES 1: TIR  |  2: SUPERIOR",peu.x + peu.w * 0.61f,yPeu + 21.0f * s,Px(13.0f, s),false,COLOR_BLANC,0);
	const int minuts = info.segons / 60;
	const int segons = info.segons % 60;
	wchar_t temps[32];
	swprintf_s(temps, 32, L"%02d:%02d", minuts, segons);
	DibuixaText(temps, peu.x + peu.w - 22.0f * s, yPeu + 22.0f * s, Px(19.0f, s), true, COLOR_DAURAT, 2);
	const wchar_t* indicacio = info.tirsDisponibles > 1 ?
		(info.blancaEnMa ? L"FALTA: 2 TIRS. MOU LA BLANCA A LA L\u00cdNIA" : L"TENS 2 TIRS - BLANCA ON HA QUEDAT") :
		(info.blancaEnMa ? L"BLANCA EN M\u00c0: ARROSSEGA SOBRE LA L\u00cdNIA (I/K)" : L"ESPAI: CARREGA I DEIXA ANAR PER TIRAR | ESC: PAUSA");
	DibuixaText(info.exploracio ? L"WASD: CAMINAR | FLETXES: GIRAR | C: SORTIR" : (info.escacs ? (L"TIRS: " + std::to_wstring(info.tirsDisponibles) + (info.blancaEnMa ? L" | BLANCA EN M\u00c0 (I/K)" : L" | R*: REI PROTEGIT | C: EXPLORAR")) : std::wstring(indicacio)), peu.x + 19.0f * s, yPeu + 43.0f * s, Px(13.0f, s), false, COLOR_GRIS, 0);
	const Rect pausa{
		d.w - 124.0f * s,
		d.h - 128.0f * s,
		108.0f * s,
		42.0f * s
	};
	const float fonsPausa[4] = { 0.025f,0.075f,0.060f,0.97f };
	RectArrodonit(pausa, fonsPausa, COLOR_DAURAT, 12.0f * s, 1.8f * s);
	Pla(pausa.x + 13.0f * s, pausa.y + 12.0f * s, 4.0f * s, 18.0f * s, COLOR_DAURAT);
	Pla(pausa.x + 21.0f * s, pausa.y + 12.0f * s, 4.0f * s, 18.0f * s, COLOR_DAURAT);
	DibuixaText(L"PAUSA", pausa.x + 70.0f * s, pausa.y + pausa.h * 0.5f, Px(14.0f, s), true, COLOR_BLANC, 1);
}

void CMenuBillar::DibuixaControls(const Disseny& d)
{
	const float s = d.s;
	const Rect& p = d.panell;

	RectArrodonit(p, COLOR_PANELL, COLOR_VORA_PANELL, 20.0f * s, 2.0f * s);
	DibuixaText(L"CONTROLS", d.w * 0.5f, p.y + 48.0f * s, Px(50.0f, s), true, COLOR_DAURAT, 1);
	Pla(p.x + 40.0f * s, p.y + 90.0f * s, p.w - 80.0f * s, 2.0f * s, COLOR_LINIA);

	const float xTecla = p.x + 40.0f * s;
	const float xAccio = p.x + 420.0f * s;
	for (int i = 0; i < N_CONTROLS; ++i)
	{
		const float yc = p.y + (CAPCALERA_PANELL + ALTURA_FILA_CONTROLS * (i + 0.5f)) * s;
		DibuixaText(CONTROLS[i].tecla, xTecla, yc, Px(22.0f, s), true, COLOR_DAURAT, 0);
		DibuixaText(CONTROLS[i].accio, xAccio, yc, Px(22.0f, s), false, COLOR_BLANC, 0);
	}

	DibuixaBoto(d.boto[0], ETIQUETA_TORNAR, m_anim[0], s);
}

void CMenuBillar::DibuixaCredits(const Disseny& d)
{
	const float s = d.s;
	const Rect& p = d.panell;

	RectArrodonit(p, COLOR_PANELL, COLOR_VORA_PANELL, 20.0f * s, 2.0f * s);
	DibuixaText(L"CRÈDITS", d.w * 0.5f, p.y + 48.0f * s, Px(50.0f, s), true, COLOR_DAURAT, 1);
	Pla(p.x + 40.0f * s, p.y + 90.0f * s, p.w - 80.0f * s, 2.0f * s, COLOR_LINIA);

	float y = p.y + CAPCALERA_PANELL * s;
	for (int i = 0; i < N_CREDITS; ++i)
	{
		const float alcada = AlturaLiniaCredits(CREDITS[i].tipus) * s;
		if (CREDITS[i].tipus == 1)
			DibuixaText(CREDITS[i].text, d.w * 0.5f, y + alcada * 0.5f, Px(20.0f, s), true, COLOR_DAURAT, 1);
		else if (CREDITS[i].tipus == 2)
			DibuixaText(CREDITS[i].text, d.w * 0.5f, y + alcada * 0.5f, Px(24.0f, s), false, COLOR_BLANC, 1);
		y += alcada;
	}

	DibuixaBoto(d.boto[0], ETIQUETA_TORNAR, m_anim[0], s);
}

void CMenuBillar::DibuixaBoto(const Rect& r, const wchar_t* etiqueta, float anim, float s)
{
	// El boto creix una mica quan esta ressaltat
	const float creix = 6.0f * s * anim;
	const Rect rr = { r.x - creix, r.y - creix * 0.5f, r.w + 2.0f * creix, r.h + creix };

	float fons[4], vora[4];
	Barreja(COLOR_BOTO, COLOR_BOTO_SEL, anim, fons);
	Barreja(COLOR_VORA_BOTO, COLOR_VORA_SEL, anim, vora);

	const Rect ombra = { rr.x, rr.y + 5.0f * s, rr.w, rr.h };
	RectArrodonit(ombra, COLOR_OMBRA_BOTO, COLOR_OMBRA_BOTO, 14.0f * s, 0.0f);
	RectArrodonit(rr, fons, vora, 14.0f * s, 2.5f * s);

	float colorText[4];
	Barreja(COLOR_BLANC, COLOR_DAURAT, anim, colorText);
	// VGI_PERFIL_BOTONS_06: fit only profile labels inside their original buttons.
	int pxText = Px(28.0f, s);
	if (m_pantalla == PANT_PERFIL || m_pantalla == PANT_EQUIPS_FUTBOL)
	{
		pxText = (std::max)(1, Px(18.0f, s));
		const float ampleText = (std::max)(1.0f, r.w - 24.0f * s);
		// Use the original width, not the animated width, to avoid font flicker.
		while (pxText > 1)
		{
			const Text* mida = ObteText(etiqueta, pxText, true);
			if (mida == nullptr || static_cast<float>(mida->w) <= ampleText) break;
			--pxText;
		}
	}
	DibuixaText(etiqueta, rr.x + rr.w * 0.5f, rr.y + rr.h * 0.5f, pxText, true, colorText, 1);
}

/* ------------------------------------------------------------------------- */
/*                         PRIMITIVES 2D (OpenGL)                            */
/* ------------------------------------------------------------------------- */

bool CMenuBillar::InicialitzaGL()
{
	if (m_programa != 0) return true;
	if (m_errorGL) return false;

	const GLuint vs = CompilaShader(GL_VERTEX_SHADER, VERTEX_MENU);
	const GLuint fs = CompilaShader(GL_FRAGMENT_SHADER, FRAGMENT_MENU);
	if (vs == 0 || fs == 0)
	{
		if (vs != 0) glDeleteShader(vs);
		if (fs != 0) glDeleteShader(fs);
		m_errorGL = true;
		return false;
	}

	GLuint programa = glCreateProgram();
	glAttachShader(programa, vs);
	glAttachShader(programa, fs);
	glLinkProgram(programa);
	glDeleteShader(vs);
	glDeleteShader(fs);

	GLint ok = 0;
	glGetProgramiv(programa, GL_LINK_STATUS, &ok);
	if (!ok)
	{
		char registre[1024];
		glGetProgramInfoLog(programa, sizeof(registre), NULL, registre);
		::OutputDebugStringA("MenuBillar: error enllacant el programa:\n");
		::OutputDebugStringA(registre);
		glDeleteProgram(programa);
		m_errorGL = true;
		return false;
	}

	m_uRect = glGetUniformLocation(programa, "uRect");
	m_uViewport = glGetUniformLocation(programa, "uViewport");
	m_uMode = glGetUniformLocation(programa, "uMode");
	m_uColor = glGetUniformLocation(programa, "uColor");
	m_uColor2 = glGetUniformLocation(programa, "uColor2");
	m_uRadi = glGetUniformLocation(programa, "uRadi");
	m_uVora = glGetUniformLocation(programa, "uVora");
	m_uTex = glGetUniformLocation(programa, "uTex");

	// Quadrat unitat (0..1) com a TRIANGLE_STRIP
	const float vertexs[8] = { 0.0f, 0.0f,  1.0f, 0.0f,  0.0f, 1.0f,  1.0f, 1.0f };

	GLint vaoAnt = 0, vboAnt = 0;
	glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vaoAnt);
	glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &vboAnt);

	glGenVertexArrays(1, &m_vao);
	glGenBuffers(1, &m_vbo);
	glBindVertexArray(m_vao);
	glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertexs), vertexs, GL_STATIC_DRAW);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (const void*)0);

	glBindVertexArray((GLuint)vaoAnt);
	glBindBuffer(GL_ARRAY_BUFFER, (GLuint)vboAnt);

	m_programa = programa;
	return true;
}

void CMenuBillar::Allibera()
{
	for (int i = 0; i < 2; ++i) {
		if (m_fotosPerfil[i]) glDeleteTextures(1, &m_fotosPerfil[i]);
		m_fotosPerfil[i] = 0; m_fotoProvada[i] = false;
	}
	NetejaTextos();
	for (size_t i = 0; i < m_previewSkins.size(); ++i)
		if (m_previewSkins[i] != 0) glDeleteTextures(1, &m_previewSkins[i]);
	m_previewSkins.clear();
	m_previewProvada.clear();
	if (m_vbo != 0) { glDeleteBuffers(1, &m_vbo); m_vbo = 0; }
	if (m_vao != 0) { glDeleteVertexArrays(1, &m_vao); m_vao = 0; }
	if (m_programa != 0) { glDeleteProgram(m_programa); m_programa = 0; }
	m_errorGL = false;
}

void CMenuBillar::Pla(float x, float y, float w, float h, const float color[4])
{
	glUniform1i(m_uMode, 0);
	glUniform4f(m_uRect, x, y, w, h);
	glUniform4fv(m_uColor, 1, color);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

void CMenuBillar::RectArrodonit(const Rect& r, const float colorFons[4], const float colorVora[4],
	float radi, float gruixVora)
{
	glUniform1i(m_uMode, 2);
	glUniform4f(m_uRect, r.x, r.y, r.w, r.h);
	glUniform4fv(m_uColor, 1, colorFons);
	glUniform4fv(m_uColor2, 1, colorVora);
	glUniform1f(m_uRadi, radi);
	glUniform1f(m_uVora, gruixVora);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

void CMenuBillar::DibuixaText(const std::wstring& text, float x, float yCentre, int pxAlt, bool negreta,
	const float color[4], int alineacio)
{
	if (text.empty()) return;
	const Text* t = ObteText(text, pxAlt, negreta);
	if (t == NULL) return;

	float x0 = x;
	if (alineacio == 1) x0 = x - t->w * 0.5f;
	else if (alineacio == 2) x0 = x - (float)t->w;

	// Ajust vertical: yCentre es el centre visual de les lletres (no de la caixa de la textura)
	float y0 = yCentre - 4.0f - 0.76f * (float)pxAlt;

	x0 = std::floor(x0 + 0.5f);
	y0 = std::floor(y0 + 0.5f);

	glBindTexture(GL_TEXTURE_2D, t->tex);
	glUniform1i(m_uMode, 1);
	glUniform4f(m_uRect, x0, y0, (float)t->w, (float)t->h);
	glUniform4fv(m_uColor, 1, color);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

const CMenuBillar::Text* CMenuBillar::ObteText(const std::wstring& text, int pxAlt, bool negreta)
{
	const std::wstring clau = text + L"|" + std::to_wstring(pxAlt) + (negreta ? L"B" : L"N");
	std::map<std::wstring, Text>::iterator it = m_textos.find(clau);
	if (it != m_textos.end()) return &it->second;

	std::vector<unsigned char> pixels;
	int ampl = 0, alt = 0;
	if (!GeneraBitmapText(text, pxAlt, negreta, pixels, ampl, alt)) return NULL;

	if (m_textos.size() > 200) NetejaTextos();		// Evita que la cache creixi sense limit

	Text t;
	t.w = ampl;
	t.h = alt;
	t.tex = 0;

	GLint textureAnt = 0, alineacioAnt = 4;
	glGetIntegerv(GL_TEXTURE_BINDING_2D, &textureAnt);
	glGetIntegerv(GL_UNPACK_ALIGNMENT, &alineacioAnt);

	glGenTextures(1, &t.tex);
	glBindTexture(GL_TEXTURE_2D, t.tex);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, ampl, alt, 0, GL_RGBA, GL_UNSIGNED_BYTE, &pixels[0]);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	glPixelStorei(GL_UNPACK_ALIGNMENT, alineacioAnt);
	glBindTexture(GL_TEXTURE_2D, (GLuint)textureAnt);

	std::pair<std::map<std::wstring, Text>::iterator, bool> r = m_textos.insert(std::make_pair(clau, t));
	return &r.first->second;
}

void CMenuBillar::NetejaTextos()
{
	for (std::map<std::wstring, Text>::iterator it = m_textos.begin(); it != m_textos.end(); ++it)
		if (it->second.tex != 0) glDeleteTextures(1, &it->second.tex);
	m_textos.clear();
}

/* ------------------------------------------------------------------------- */
/*                  SKINS DE LA BOLA BLANCA (pantalla del menu)              */
/* ------------------------------------------------------------------------- */

// Carrega (una sola vegada) la imatge de previsualitzacio d'una skin. Retorna 0 si no existeix.
GLuint CMenuBillar::ObtePreviewSkin(int index)
{
	const int n = ControladorSkinBlanca::NumSkins();
	if (index < 0 || index >= n) return 0;
	if ((int)m_previewSkins.size() != n)
	{
		m_previewSkins.assign(n, 0);
		m_previewProvada.assign(n, 0);
	}
	if (!m_previewProvada[index])
	{
		m_previewProvada[index] = 1;
		const GLint id = loadIMA_SOIL(ControladorSkinBlanca::PreviewSkin(index));
		if (id > 0) m_previewSkins[index] = (GLuint)id;
	}
	return m_previewSkins[index];
}

void CMenuBillar::DibuixaImatge(const Rect& r, GLuint textura)
{
	const float blanc[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
	glBindTexture(GL_TEXTURE_2D, textura);
	glUniform1i(m_uMode, 3);
	glUniform4f(m_uRect, r.x, r.y, r.w, r.h);
	glUniform4fv(m_uColor, 1, blanc);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

// Boto amb una fletxa (direccio -1 = esquerra, +1 = dreta)
void CMenuBillar::DibuixaFletxa(const Rect& r, int direccio, float anim, float s)
{
	const float creix = 4.0f * s * anim;
	const Rect rr = { r.x - creix, r.y - creix, r.w + 2.0f * creix, r.h + 2.0f * creix };

	float fons[4], vora[4];
	Barreja(COLOR_BOTO, COLOR_BOTO_SEL, anim, fons);
	Barreja(COLOR_VORA_BOTO, COLOR_VORA_SEL, anim, vora);
	const Rect ombra = { rr.x, rr.y + 5.0f * s, rr.w, rr.h };
	RectArrodonit(ombra, COLOR_OMBRA_BOTO, COLOR_OMBRA_BOTO, 14.0f * s, 0.0f);
	RectArrodonit(rr, fons, vora, 14.0f * s, 2.5f * s);

	const float mida = (std::min)(rr.w, rr.h) * 0.60f;
	const Rect tri = { rr.x + (rr.w - mida) * 0.5f, rr.y + (rr.h - mida) * 0.5f, mida, mida };
	float colorFletxa[4];
	Barreja(COLOR_DAURAT, COLOR_BLANC, anim, colorFletxa);
	glUniform1i(m_uMode, 4);
	glUniform4f(m_uRect, tri.x, tri.y, tri.w, tri.h);
	glUniform4fv(m_uColor, 1, colorFletxa);
	glUniform1f(m_uRadi, direccio < 0 ? -1.0f : 1.0f);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

void CMenuBillar::DibuixaEquipsFutbol(const Disseny& d)
{
    const float s = d.s;
    const Rect& p = d.panell;
    RectArrodonit(p, COLOR_PANELL, COLOR_VORA_PANELL, 20*s, 2*s);
    DibuixaText(L"TRIA ELS EQUIPS", d.w*0.5f, p.y+48*s, Px(32,s), true, COLOR_DAURAT, 1);
    DibuixaText(L"Una equipaci\u00f3 per a cada jugador", d.w*0.5f, p.y+85*s, Px(16,s), false, COLOR_BLANC, 1);
    const float card[4] = {0.035f,0.075f,0.065f,1};
    for (int j=0; j<2; ++j) {
        const auto& eq = EquipacionsFutbol::obte(m_equipFutbol[j]);
        const float x = p.x+(40.0f+j*400.0f)*s, cx = x+180*s;
        RectArrodonit(Rect{x,p.y+112*s,360*s,275*s}, card, COLOR_VORA_PANELL, 14*s, 1.5f*s);
        DibuixaText(L"JUGADOR " + std::to_wstring(j+1), cx, p.y+140*s, Px(17,s), true, COLOR_DAURAT, 1);
        // Shirt preview: sleeves, body, vertical stripes, shorts.
        Pla(cx-85*s,p.y+185*s,45*s,47*s,eq.principal);
        Pla(cx+40*s,p.y+185*s,45*s,47*s,eq.principal);
        RectArrodonit(Rect{cx-49*s,p.y+178*s,98*s,112*s},eq.principal,eq.accent,7*s,1*s);
        if (eq.ratlles) {
            Pla(cx-30*s,p.y+184*s,19*s,100*s,eq.accent);
            Pla(cx+11*s,p.y+184*s,19*s,100*s,eq.accent);
        } else {
            Pla(cx-28*s,p.y+182*s,56*s,7*s,eq.accent);
        }
        Pla(cx-44*s,p.y+294*s,40*s,27*s,eq.pantalons);
        Pla(cx+4*s,p.y+294*s,40*s,27*s,eq.pantalons);
        DibuixaText(eq.nom, cx, p.y+350*s, Px(25,s), true, COLOR_BLANC, 1);
        DibuixaFletxa(d.boto[j*2], -1, m_anim[j*2], s);
        DibuixaFletxa(d.boto[j*2+1], 1, m_anim[j*2+1], s);
    }
    DibuixaBoto(d.boto[4], L"COMEN\u00c7AR PARTIDA", m_anim[4], s);
    DibuixaBoto(d.boto[5], L"TORNAR", m_anim[5], s);
}

void CMenuBillar::DibuixaSkins(const Disseny& d)
{
	const float s = d.s;
	const Rect& p = d.panell;
	const float cx = p.x + p.w * 0.5f;
	if (m_triaSkinEscacs) {
		const bool ma = m_skinMostrada == 1;
		const float ivori[4] = { 0.96f,0.91f,0.79f,1 }, fons[4] = { 0.045f,0.065f,0.10f,1 };
		RectArrodonit(p, COLOR_PANELL, COLOR_VORA_PANELL, 20 * s, 2 * s);
		DibuixaText(L"CHESS BILLIARDS", cx, p.y + 40 * s, Px(39, s), true, COLOR_DAURAT, 1);
		DibuixaText(L"Tria la teva skin. El tac es mant\u00e9.", cx, p.y + 76 * s, Px(18, s), false, COLOR_GRIS, 1);
		Pla(p.x + 40 * s, p.y + 102 * s, p.w - 80 * s, 2 * s, COLOR_LINIA);
		const Rect marc{ p.x + 82 * s,p.y + 124 * s,280 * s,280 * s };
		RectArrodonit(marc, fons, COLOR_DAURAT, 16 * s, 2 * s);
		const float x = marc.x + marc.w * 0.5f, y = marc.y + marc.h * 0.5f;
		if (!ma) {
			const GLuint tex = ObtePreviewSkin(0);
			if (tex) DibuixaImatge(Rect{ marc.x + 6 * s,marc.y + 6 * s,marc.w - 12 * s,marc.h - 12 * s }, tex);
			else RectArrodonit(Rect{ x - 65 * s,y - 65 * s,130 * s,130 * s }, ivori, COLOR_DAURAT, 65 * s, 2 * s);
		}
		else {
			static GLint texReial = -1;
			if (texReial < 0) {
				const GLint id = loadIMA_SOIL("textures/escacs_bola_reial_preview_v54.png");
				texReial = id > 0 ? id : 0;
			}
			if (texReial > 0) DibuixaImatge(Rect{ marc.x + 6 * s,marc.y + 6 * s,marc.w - 12 * s,marc.h - 12 * s }, (GLuint)texReial);
			else RectArrodonit(Rect{ x - 72 * s,y - 72 * s,144 * s,144 * s }, ivori, COLOR_DAURAT, 72 * s, 7 * s);
		}
		DibuixaFletxa(d.boto[0], -1, m_anim[0], s);
		DibuixaFletxa(d.boto[1], 1, m_anim[1], s);
		const float infoX = p.x + 620 * s;
		DibuixaText(ma ? L"BOLA REIAL" : L"BOLA BLANCA", infoX, p.y + 159 * s, Px(29, s), true, COLOR_BLANC, 1);
		DibuixaText(ma ? L"Marbre i or - mida +15%" : L"Estil tradicional", infoX, p.y + 200 * s, Px(18, s), false, COLOR_GRIS, 1);
		DibuixaText(L"Mateixa f\u00edsica", infoX, p.y + 232 * s, Px(16, s), false, COLOR_GRIS, 1);
		DibuixaText(ma ? L"2 / 2" : L"1 / 2", x, p.y + 432 * s, Px(16, s), true, COLOR_DAURAT, 1);
		DibuixaBoto(d.boto[2], L"JUGAR", m_anim[2], s);
		DibuixaBoto(d.boto[3], ETIQUETA_TORNAR, m_anim[3], s);
		return;
	}
	const int n = ControladorSkinBlanca::NumSkins();

	RectArrodonit(p, COLOR_PANELL, COLOR_VORA_PANELL, 20.0f * s, 2.0f * s);
	DibuixaText(m_skinsAbansDeJugar ? L"BILLAR CL\u00c0SSIC" : L"PERSONALITZACI\u00d3", cx, p.y + 40.0f * s, Px(42.0f, s), true, COLOR_DAURAT, 1);
	DibuixaText(m_skinsAbansDeJugar ? L"Tria el personatge i comen\u00e7a la partida" : L"Tria la teva bola de tir", cx, p.y + 76.0f * s, Px(18.0f, s), false, COLOR_GRIS, 1);
	Pla(p.x + 40.0f * s, p.y + 102.0f * s, p.w - 80.0f * s, 2.0f * s, COLOR_LINIA);
	Pla(p.x + 445.0f * s, p.y + 128.0f * s, 1.0f * s, 280.0f * s, COLOR_LINIA);
	const float infoX = p.x + 620.0f * s;

	// ---- Marc amb la previsualitzacio de la skin (nomes se'n veu una) ----
	const bool triada = (m_skinMostrada == m_skinActiva);
	const Rect marc = { p.x + 82.0f * s, p.y + 124.0f * s, 280.0f * s, 280.0f * s };
	const float fonsMarc[4] = { 0.04f, 0.11f, 0.08f, 1.0f };
	RectArrodonit(marc, fonsMarc, triada ? COLOR_VORA_SEL : COLOR_VORA_BOTO, 16.0f * s, 3.0f * s);
	const GLuint tex = ObtePreviewSkin(m_skinMostrada);
	if (tex != 0)
		DibuixaImatge(Rect{ marc.x + 6.0f * s, marc.y + 6.0f * s, marc.w - 12.0f * s, marc.h - 12.0f * s }, tex);
	else
		DibuixaText(L"SENSE PREVISUALITZACI\u00d3", marc.x + marc.w * 0.5f, marc.y + marc.h * 0.5f, Px(16.0f, s), false, COLOR_GRIS, 1);

	// ---- Fletxes a cada costat de la skin ----
	DibuixaFletxa(d.boto[0], -1, m_anim[0], s);
	DibuixaFletxa(d.boto[1], +1, m_anim[1], s);

	// ---- Nom, descripcio i posicio (1 / n) ----
	DibuixaText(ControladorSkinBlanca::NomVisibleSkin(m_skinMostrada), infoX, p.y + 159.0f * s, Px(34.0f, s), true, COLOR_BLANC, 1);
	const std::string nomSkin = ControladorSkinBlanca::NomSkin(m_skinMostrada);
	const wchar_t* entorn = nomSkin == "Armadillo" ? L"Entorn: Selva" : nomSkin == "Pingui" ? L"Entorn: Glacera" : nomSkin == "Tortuga" ? L"Entorn: Platja tropical" : L"Entorn: Sala espacial";
	DibuixaText(entorn, infoX, p.y + 200.0f * s, Px(18.0f, s), false, COLOR_GRIS, 1);
	DibuixaText(triada ? L"Equipada" : L"Disponible", infoX, p.y + 245.0f * s, Px(18.0f, s), true, COLOR_DAURAT, 1);
	wchar_t pos[32];
	swprintf_s(pos, L"%d / %d", m_skinMostrada + 1, n);
	DibuixaText(pos, marc.x + marc.w * 0.5f, p.y + 432.0f * s, Px(16.0f, s), true, COLOR_DAURAT, 1);

	// ---- Boto SELECCIONAR (o SELECCIONADA si ja es la skin triada) ----
	if (m_skinsAbansDeJugar)
	{
		DibuixaBoto(d.boto[2], L"JUGAR", m_anim[2], s);
	}
	else if (triada)
	{
		DibuixaBoto(d.boto[2], L"APLICADA", 0.0f, s);
	}
	else
	{
		DibuixaBoto(d.boto[2], L"SELECCIONAR", m_anim[2], s);
	}

	DibuixaBoto(d.boto[3], ETIQUETA_TORNAR, m_anim[3], s);
}
