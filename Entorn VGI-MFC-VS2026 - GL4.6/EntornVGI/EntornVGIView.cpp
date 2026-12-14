//******** PRACTICA VISUALITZACIÓ GRÀFICA INTERACTIVA (Escola Enginyeria - UAB)
//******** Entorn bàsic VS2026 MULTIFINESTRA amb OpenGL 4.6, interfície MFC i llibreries GLM
//******** Ferran Poveda, Marc Vivet, Carme Julià, Débora Gil, Enric Martí Gòdia (Setembre 2026)
// EntornVGIView.cpp: implementación de la clase CEntornVGIView
// FUNCIONS:		- Control del bucle principal (OnPaint)
//					- Control teclat (OnKeyDown)
//					- Control mouse interactiu i botons mouse 
//							(OnLButtomDown, OnRButtomDown, OnMouseMove)
//					- Control opcions de menú (On*, OnUpdate*)
//					- Control de color de fons per teclat (FONS)
//					- Transformacions Geomètriques Interactives via mouse
//
//    Versió 2.0:	- Canvi de color de l'objecte per teclat (OBJ)
//					- Fixar Transformacions Geomètriques desactivant opcions Transforma (INSERT dins opcions Transforma)
//					- Esborrar Transformacions Geomètriques fixades (DELETE dins opcions Transforma)
//					- Fixar Traslació pantalla fora de l'opció Vista->Pan? (INSERT dins opció Vista->Pan?)
//					- Esborrar Traslació pantalla fixada (DELETE dins opció Vista->Pan?)
//
//	  Versió 2.2:	- Opció VISTA --> Satèl.lit: Punt de Vista en moviment segons moviment mouse
//
//	  Versió 2.5:	- Afegits objectes cubRGB i Tie (nau Star Wars fet per alumnes)
//					- Opció VISTA --> FullScreen?: Opció FullScreen per menú i per PopUp menu enmig pantalla. Té un bug al restaurar pantalla 
//													normal (inclos menú IDR_MENU_WINDOW)
// EntornVGIView.cpp: implementación de la clase CEntornVGIView
//

#include "pch.h"
//#include "framework.h"

// Se pueden definir SHARED_HANDLERS en un proyecto ATL implementando controladores de vista previa, miniatura
// y filtro de búsqueda, y permiten compartir código de documentos con ese proyecto.
#ifndef SHARED_HANDLERS
#include "EntornVGI.h"
#endif

#include "EntornVGIDoc.h"
#include "EntornVGIView.h"
#include "visualitzacio.h"	// Entorn VGI: Include funcions de projeció i il.luminació
#include "escena.h"			// Entorn VGI: Include funcions d'objectes OpenGL
#include <algorithm>
#include <limits>
#include <cmath>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/matrix_transform.hpp>
//#include "fractals.h"		// Entorn VGI: FRACTALS. Include funcions fractals

void SoXocBoles();
void SoCopTac();
void SoXocBanda();
void SoBolaForat();

namespace {
	// En Chess Billar, la blanca es concedeix al jugador que rep el torn.
	// Cada jugador colpeja des del seu costat, directament davant del seu rei.
	constexpr float DISTANCIA_BLANCA_DAVANT_REI = 0.72f;
	constexpr float DISTANCIA_MAXIMA_BLANCA_DAVANT_REI = 2.50f;

	glm::vec2 PosicioReiJugadorEscacs(int jugador, const glm::vec2 posicions[15],
		const bool actives[15], bool taulaBlender)
	{
		const bool jugadorU = jugador != 2;
		const int indexRei = jugadorU ? 5 : 13; // indices 0-based: boles 6 i 14.
		const float pas = PasCasellaEscacs(taulaBlender);
		const glm::vec2 posicioInicial(jugadorU ? -6.0f * pas : 6.0f * pas, 0.0f);
		return actives[indexRei] ? posicions[indexRei] : posicioInicial;
	}
}


#ifdef _DEBUG
#define new DEBUG_NEW
#endif

///////////////////////////////////////////////////////////////////////////////////////////////////////////
// CEntornVGIView

IMPLEMENT_DYNCREATE(CEntornVGIView, CView)

BEGIN_MESSAGE_MAP(CEntornVGIView, CView)
	ON_COMMAND(ID_CAMERA_TIR, &CEntornVGIView::OnCameraTir)
	ON_COMMAND(ID_CAMERA_SUPERIOR, &CEntornVGIView::OnCameraSuperior)
	// Comandos de impresión estándar
	ON_COMMAND(ID_FILE_PRINT, &CView::OnFilePrint)
	ON_COMMAND(ID_FILE_PRINT_DIRECT, &CView::OnFilePrint)
	ON_COMMAND(ID_FILE_PRINT_PREVIEW, &CEntornVGIView::OnFilePrintPreview)
	ON_WM_CONTEXTMENU()
	ON_WM_RBUTTONUP()
	ON_WM_CREATE()
	ON_WM_DESTROY()
	ON_WM_KEYDOWN()
	ON_WM_SETCURSOR()
	ON_WM_KEYUP()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_MOUSEMOVE()
	ON_WM_MOUSEWHEEL()
	ON_WM_PAINT()
	ON_WM_RBUTTONDOWN()
	ON_WM_SIZE()
	ON_WM_TIMER()
	ON_COMMAND(ID_CAMERA_ESFERICA, &CEntornVGIView::OnCameraEsferica)
	ON_UPDATE_COMMAND_UI(ID_CAMERA_ESFERICA, &CEntornVGIView::OnUpdateCameraEsferica)
	ON_COMMAND(ID_CAMERA_MOBIL, &CEntornVGIView::OnCameraMobil)
	ON_UPDATE_COMMAND_UI(ID_CAMERA_MOBIL, &CEntornVGIView::OnUpdateCameraMobil)
	ON_COMMAND(ID_CAMERA_ZOOM, &CEntornVGIView::OnCameraZoom)
	ON_UPDATE_COMMAND_UI(ID_CAMERA_ZOOM, &CEntornVGIView::OnUpdateCameraZoom)
	ON_COMMAND(ID_CAMERA_ZOOM_ORTO, &CEntornVGIView::OnCameraZoomOrto)
	ON_UPDATE_COMMAND_UI(ID_CAMERA_ZOOM_ORTO, &CEntornVGIView::OnUpdateCameraZoomOrto)
	ON_COMMAND(ID_CAMERA_SATELIT, &CEntornVGIView::OnCameraSatelit)
	ON_UPDATE_COMMAND_UI(ID_CAMERA_SATELIT, &CEntornVGIView::OnUpdateCameraSatelit)
	ON_COMMAND(ID_CAMERA_POLARS_X, &CEntornVGIView::OnCameraPolarsX)
	ON_UPDATE_COMMAND_UI(ID_CAMERA_POLARS_X, &CEntornVGIView::OnUpdateCameraPolarsX)
	ON_COMMAND(ID_CAMERA_POLARS_Y, &CEntornVGIView::OnCameraPolarsY)
	ON_UPDATE_COMMAND_UI(ID_CAMERA_POLARS_Y, &CEntornVGIView::OnUpdateCameraPolarsY)
	ON_COMMAND(ID_CAMERA_POLARS_Z, &CEntornVGIView::OnCameraPolarsZ)
	ON_UPDATE_COMMAND_UI(ID_CAMERA_POLARS_Z, &CEntornVGIView::OnUpdateCameraPolarsZ)
	ON_COMMAND(ID_CAMERA_NAVEGA, &CEntornVGIView::OnCameraNavega)
	ON_UPDATE_COMMAND_UI(ID_CAMERA_NAVEGA, &CEntornVGIView::OnUpdateCameraNavega)
	ON_COMMAND(ID_CAMERA_ORIGEN_NAVEGA, &CEntornVGIView::OnCameraOrigenNavega)
	ON_COMMAND(ID_CAMERA_GEODE, &CEntornVGIView::OnCameraGeode)
	ON_UPDATE_COMMAND_UI(ID_CAMERA_GEODE, &CEntornVGIView::OnUpdateCameraGeode)
	ON_COMMAND(ID_CAMERA_ORIGEN_GEODE, &CEntornVGIView::OnCameraOrigenGeode)
	ON_COMMAND(ID_ARXIU_OBRIR_FRACTAL, &CEntornVGIView::OnArxiuObrirFractal)
	ON_COMMAND(ID_ARXIU_OBRIR_FONT_LLUM, &CEntornVGIView::OnArxiuObrirFontLlum)
	ON_COMMAND(ID_ARXIU_OBRIR_SKYBOX, &CEntornVGIView::OnArxiuObrirSkybox)
	ON_COMMAND(ID_ARXIU_OBRIR_OBJ, &CEntornVGIView::OnArxiuObrirOBJ)
	ON_COMMAND(ID_VISTA_FULLSCREEN, &CEntornVGIView::OnVistaFullScreen)
	ON_UPDATE_COMMAND_UI(ID_VISTA_FULLSCREEN, &CEntornVGIView::OnUpdateVistaFullScreen)
	ON_COMMAND(ID_VISTA_PAN, &CEntornVGIView::OnVistaPan)
	ON_UPDATE_COMMAND_UI(ID_VISTA_PAN, &CEntornVGIView::OnUpdateVistaPan)
	ON_COMMAND(ID_VISTA_ORIGEN_PAN, &CEntornVGIView::OnVistaOrigenPan)
	ON_COMMAND(ID_VISTA_EIXOS, &CEntornVGIView::OnVistaEixos)
	ON_UPDATE_COMMAND_UI(ID_VISTA_EIXOS, &CEntornVGIView::OnUpdateVistaEixos)
	ON_COMMAND(ID_VISTA_SKYBOX, &CEntornVGIView::OnVistaSkybox)
	ON_UPDATE_COMMAND_UI(ID_VISTA_SKYBOX, &CEntornVGIView::OnUpdateVistaSkybox)
	ON_COMMAND(ID_PROJECCIO_PERSPECTIVA, &CEntornVGIView::OnProjeccioPerspectiva)
	ON_UPDATE_COMMAND_UI(ID_PROJECCIO_PERSPECTIVA, &CEntornVGIView::OnUpdateProjeccioPerspectiva)
	ON_COMMAND(ID_OBJECTE_CAP, &CEntornVGIView::OnObjecteCap)
	ON_UPDATE_COMMAND_UI(ID_OBJECTE_CAP, &CEntornVGIView::OnUpdateObjecteCap)
	ON_COMMAND(ID_OBJECTE_CUB, &CEntornVGIView::OnObjecteCub)
	ON_UPDATE_COMMAND_UI(ID_OBJECTE_CUB, &CEntornVGIView::OnUpdateObjecteCub)

	ON_COMMAND(ID_OBJECTE_BILLAR, &CEntornVGIView::OnObjecteBillar)

	ON_COMMAND(ID_OBJECTE_CUB_RGB, &CEntornVGIView::OnObjecteCubRGB)
	ON_UPDATE_COMMAND_UI(ID_OBJECTE_CUB_RGB, &CEntornVGIView::OnUpdateObjecteCubRGB)
	ON_COMMAND(ID_OBJECTE_ESFERA, &CEntornVGIView::OnObjecteEsfera)
	ON_UPDATE_COMMAND_UI(ID_OBJECTE_ESFERA, &CEntornVGIView::OnUpdateObjecteEsfera)
	ON_COMMAND(ID_OBJECTE_TETERA, &CEntornVGIView::OnObjecteTetera)
	ON_UPDATE_COMMAND_UI(ID_OBJECTE_TETERA, &CEntornVGIView::OnUpdateObjecteTetera)
	ON_COMMAND(ID_OBJECTE_ARC, &CEntornVGIView::OnObjecteArc)
	ON_UPDATE_COMMAND_UI(ID_OBJECTE_ARC, &CEntornVGIView::OnUpdateObjecteArc)
	ON_COMMAND(ID_CORBES_BEZIER, &CEntornVGIView::OnCorbesBezier)
	ON_UPDATE_COMMAND_UI(ID_CORBES_BEZIER, &CEntornVGIView::OnUpdateCorbesBezier)
	ON_COMMAND(ID_CORBES_LEMNISCATA, &CEntornVGIView::OnCorbesLemniscata)
	ON_UPDATE_COMMAND_UI(ID_CORBES_LEMNISCATA, &CEntornVGIView::OnUpdateCorbesLemniscata)
	ON_COMMAND(ID_CORBES_BSPLINE, &CEntornVGIView::OnCorbesBSpline)
	ON_UPDATE_COMMAND_UI(ID_CORBES_BSPLINE, &CEntornVGIView::OnUpdateCorbesBSpline)
	ON_COMMAND(ID_CORBES_HERMITTE, &CEntornVGIView::OnCorbesHermitte)
	ON_UPDATE_COMMAND_UI(ID_CORBES_HERMITTE, &CEntornVGIView::OnUpdateCorbesHermitte)
	ON_COMMAND(ID_CORBES_CATMULL_ROM, &CEntornVGIView::OnCorbesCatmullRom)
	ON_UPDATE_COMMAND_UI(ID_CORBES_CATMULL_ROM, &CEntornVGIView::OnUpdateCorbesCatmullRom)
	ON_COMMAND(ID_CORBES_PUNTS_CONTROL, &CEntornVGIView::OnCorbesPuntsControl)
	ON_UPDATE_COMMAND_UI(ID_CORBES_PUNTS_CONTROL, &CEntornVGIView::OnUpdateCorbesPuntsControl)
	ON_COMMAND(ID_CORBES_TRIEDRE_FRENET, &CEntornVGIView::OnCorbesTriedreFrenet)
	ON_UPDATE_COMMAND_UI(ID_CORBES_TRIEDRE_FRENET, &CEntornVGIView::OnUpdateCorbesTriedreFrenet)
	ON_COMMAND(ID_OBJECTE_MATRIU_PRIMITIVES, &CEntornVGIView::OnObjecteMatriuPrimitives)
	ON_UPDATE_COMMAND_UI(ID_OBJECTE_MATRIU_PRIMITIVES, &CEntornVGIView::OnUpdateObjecteMatriuPrimitives)
	ON_COMMAND(ID_OBJECTE_MATRIU_PRIMITIVES_VAO, &CEntornVGIView::OnObjecteMatriuPrimitivesVAO)
	ON_UPDATE_COMMAND_UI(ID_OBJECTE_MATRIU_PRIMITIVES_VAO, &CEntornVGIView::OnUpdateObjecteMatriuPrimitivesVAO)
	ON_COMMAND(ID_OBJECTE_TIE, &CEntornVGIView::OnObjecteTie)
	ON_UPDATE_COMMAND_UI(ID_OBJECTE_TIE, &CEntornVGIView::OnUpdateObjecteTie)
	ON_COMMAND(ID_TRANSFORMA_TRASLACIO, &CEntornVGIView::OnTransformaTraslacio)
	ON_UPDATE_COMMAND_UI(ID_TRANSFORMA_TRASLACIO, &CEntornVGIView::OnUpdateTransformaTraslacio)
	ON_COMMAND(ID_TRANSFORMA_ORIGEN_TRASLACIO, &CEntornVGIView::OnTransformaOrigenTraslacio)
	ON_COMMAND(ID_TRANSFORMA_ROTACIO, &CEntornVGIView::OnTransformaRotacio)
	ON_UPDATE_COMMAND_UI(ID_TRANSFORMA_ROTACIO, &CEntornVGIView::OnUpdateTransformaRotacio)
	ON_COMMAND(ID_TRANSFORMA_ORIGEN_ROTACIO, &CEntornVGIView::OnTransformaOrigenRotacio)
	ON_COMMAND(ID_TRANSFORMA_ESCALAT, &CEntornVGIView::OnTransformaEscalat)
	ON_UPDATE_COMMAND_UI(ID_TRANSFORMA_ESCALAT, &CEntornVGIView::OnUpdateTransformaEscalat)
	ON_COMMAND(ID_TRANSFORMA_ORIGEN_ESCALAT, &CEntornVGIView::OnTransformaOrigenEscalat)
	ON_COMMAND(ID_TRANSFORMA_MOBIL_X, &CEntornVGIView::OnTransformaMobilX)
	ON_UPDATE_COMMAND_UI(ID_TRANSFORMA_MOBIL_X, &CEntornVGIView::OnUpdateTransformaMobilX)
	ON_COMMAND(ID_TRANSFORMA_MOBIL_Y, &CEntornVGIView::OnTransformaMobilY)
	ON_UPDATE_COMMAND_UI(ID_TRANSFORMA_MOBIL_Y, &CEntornVGIView::OnUpdateTransformaMobilY)
	ON_COMMAND(ID_TRANSFORMA_MOBIL_Z, &CEntornVGIView::OnTransformaMobilZ)
	ON_UPDATE_COMMAND_UI(ID_TRANSFORMA_MOBIL_Z, &CEntornVGIView::OnUpdateTransformaMobilZ)
	ON_COMMAND(ID_OCULTACIONS_FRONT_FACES, &CEntornVGIView::OnOcultacionsFrontFaces)
	ON_UPDATE_COMMAND_UI(ID_OCULTACIONS_FRONT_FACES, &CEntornVGIView::OnUpdateOcultacionsFrontFaces)
	ON_COMMAND(ID_OCULTACIONS_TEST_VISIBILITAT, &CEntornVGIView::OnOcultacionsTestVisibilitat)
	ON_UPDATE_COMMAND_UI(ID_OCULTACIONS_TEST_VISIBILITAT, &CEntornVGIView::OnUpdateOcultacionsTestVisibilitat)
	ON_COMMAND(ID_OCULTACIONS_ZBUFFER, &CEntornVGIView::OnOcultacionsZBuffer)
	ON_UPDATE_COMMAND_UI(ID_OCULTACIONS_ZBUFFER, &CEntornVGIView::OnUpdateOcultacionsZBuffer)
	ON_COMMAND(ID_ILUMINACIO_LLUM_FIXE, &CEntornVGIView::OnIluminacioLlumFixe)
	ON_UPDATE_COMMAND_UI(ID_ILUMINACIO_LLUM_FIXE, &CEntornVGIView::OnUpdateIluminacioLlumFixe)
	ON_COMMAND(ID_ILUMINACIO_CARES_FRONT_BACK, &CEntornVGIView::OnIluminacioCaresFrontBack)
	ON_UPDATE_COMMAND_UI(ID_ILUMINACIO_CARES_FRONT_BACK, &CEntornVGIView::OnUpdateIluminacioCaresFrontBack)
	ON_COMMAND(ID_ILUMINACIO_PUNTS, &CEntornVGIView::OnIluminacioPunts)
	ON_UPDATE_COMMAND_UI(ID_ILUMINACIO_PUNTS, &CEntornVGIView::OnUpdateIluminacioPunts)
	ON_COMMAND(ID_ILUMINACIO_FILFERROS, &CEntornVGIView::OnIluminacioFilferros)
	ON_UPDATE_COMMAND_UI(ID_ILUMINACIO_FILFERROS, &CEntornVGIView::OnUpdateIluminacioFilferros)
	ON_COMMAND(ID_ILUMINACIO_PLANA, &CEntornVGIView::OnIluminacioPlana)
	ON_UPDATE_COMMAND_UI(ID_ILUMINACIO_PLANA, &CEntornVGIView::OnUpdateIluminacioPlana)
	ON_COMMAND(ID_ILUMINACIO_SUAU, &CEntornVGIView::OnIluminacioSuau)
	ON_UPDATE_COMMAND_UI(ID_ILUMINACIO_SUAU, &CEntornVGIView::OnUpdateIluminacioSuau)
	ON_COMMAND(ID_MATERIAL_MATERIAL_COLOR, &CEntornVGIView::OnMaterialMaterialColor)
	ON_UPDATE_COMMAND_UI(ID_MATERIAL_MATERIAL_COLOR, &CEntornVGIView::OnUpdateMaterialMaterialColor)
	ON_COMMAND(ID_MATERIAL_EMISSIO, &CEntornVGIView::OnMaterialEmissio)
	ON_UPDATE_COMMAND_UI(ID_MATERIAL_EMISSIO, &CEntornVGIView::OnUpdateMaterialEmissio)
	ON_COMMAND(ID_MATERIAL_AMBIENT, &CEntornVGIView::OnMaterialAmbient)
	ON_UPDATE_COMMAND_UI(ID_MATERIAL_AMBIENT, &CEntornVGIView::OnUpdateMaterialAmbient)
	ON_COMMAND(ID_MATERIAL_DIFUSA, &CEntornVGIView::OnMaterialDifusa)
	ON_UPDATE_COMMAND_UI(ID_MATERIAL_DIFUSA, &CEntornVGIView::OnUpdateMaterialDifusa)
	ON_COMMAND(ID_MATERIAL_ESPECULAR, &CEntornVGIView::OnMaterialEspecular)
	ON_UPDATE_COMMAND_UI(ID_MATERIAL_ESPECULAR, &CEntornVGIView::OnUpdateMaterialEspecular)
	ON_COMMAND(ID_ILUMINACIO_TEXTURES, &CEntornVGIView::OnIluminacioTextures)
	ON_UPDATE_COMMAND_UI(ID_ILUMINACIO_TEXTURES, &CEntornVGIView::OnUpdateIluminacioTextures)
	ON_COMMAND(ID_TEXTURA_IMATGE_SOIL, &CEntornVGIView::OnTexturaImatgeSOIL)
	ON_UPDATE_COMMAND_UI(ID_TEXTURA_IMATGE_SOIL, &CEntornVGIView::OnUpdateTexturaImatgeSOIL)
	ON_COMMAND(ID_TEXTURA_FLAG_INVERT_Y, &CEntornVGIView::OnTexturaFlagInvertY)
	ON_UPDATE_COMMAND_UI(ID_TEXTURA_FLAG_INVERT_Y, &CEntornVGIView::OnUpdateTexturaFlagInvertY)
	ON_COMMAND(ID_LLUMS_LLUM_AMBIENT, &CEntornVGIView::OnLlumsLlumAmbient)
	ON_UPDATE_COMMAND_UI(ID_LLUMS_LLUM_AMBIENT, &CEntornVGIView::OnUpdateLlumsLlumAmbient)
	ON_COMMAND(ID_LLUMS_LLUM_0, &CEntornVGIView::OnLlumsLlum0)
	ON_UPDATE_COMMAND_UI(ID_LLUMS_LLUM_0, &CEntornVGIView::OnUpdateLlumsLlum0)
	ON_COMMAND(ID_LLUMS_LLUM_1, &CEntornVGIView::OnLlumsLlum1)
	ON_UPDATE_COMMAND_UI(ID_LLUMS_LLUM_1, &CEntornVGIView::OnUpdateLlumsLlum1)
	ON_COMMAND(ID_LLUMS_LLUM2, &CEntornVGIView::OnLlumsLlum2)
	ON_UPDATE_COMMAND_UI(ID_LLUMS_LLUM2, &CEntornVGIView::OnUpdateLlumsLlum2)
	ON_COMMAND(ID_LLUMS_LLUM3, &CEntornVGIView::OnLlumsLlum3)
	ON_UPDATE_COMMAND_UI(ID_LLUMS_LLUM3, &CEntornVGIView::OnUpdateLlumsLlum3)
	ON_COMMAND(ID_LLUMS_LLUM4, &CEntornVGIView::OnLlumsLlum4)
	ON_UPDATE_COMMAND_UI(ID_LLUMS_LLUM4, &CEntornVGIView::OnUpdateLlumsLlum4)
	ON_COMMAND(ID_LLUMS_LLUM5, &CEntornVGIView::OnLlumsLlum5)
	ON_UPDATE_COMMAND_UI(ID_LLUMS_LLUM5, &CEntornVGIView::OnUpdateLlumsLlum5)
	ON_COMMAND(ID_LLUMS_LLUM6, &CEntornVGIView::OnLlumsLlum6)
	ON_UPDATE_COMMAND_UI(ID_LLUMS_LLUM6, &CEntornVGIView::OnUpdateLlumsLlum6)
	ON_COMMAND(ID_LLUMS_LLUM7, &CEntornVGIView::OnLlumsLlum7)
	ON_UPDATE_COMMAND_UI(ID_LLUMS_LLUM7, &CEntornVGIView::OnUpdateLlumsLlum7)
	ON_COMMAND(ID_SHADERS_FLAT, &CEntornVGIView::OnShadersFlat)
	ON_UPDATE_COMMAND_UI(ID_SHADERS_FLAT, &CEntornVGIView::OnUpdateShadersFlat)
	ON_COMMAND(ID_SHADERS_GOURAUD, &CEntornVGIView::OnShadersGouraud)
	ON_UPDATE_COMMAND_UI(ID_SHADERS_GOURAUD, &CEntornVGIView::OnUpdateShadersGouraud)
	ON_UPDATE_COMMAND_UI(ID_SHADERS_PHONG, &CEntornVGIView::OnUpdateShadersPhong)
	ON_COMMAND(ID_SHADERS_PHONG, &CEntornVGIView::OnShadersPhong)
	ON_COMMAND(ID_SHADERS_LOAD_FILES, &CEntornVGIView::OnShadersLoadFiles)
	ON_UPDATE_COMMAND_UI(ID_SHADERS_LOAD_FILES, &CEntornVGIView::OnUpdateShadersLoadFiles)
	ON_COMMAND(ID_SHADERS_PBINARY_READ, &CEntornVGIView::OnShadersPBinaryRead)
	ON_UPDATE_COMMAND_UI(ID_SHADERS_PBINARY_READ, &CEntornVGIView::OnUpdateShadersPBinaryRead)
	ON_COMMAND(ID_SHADERS_PBINARY_WRITE, &CEntornVGIView::OnShadersPBinaryWrite)

END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////////////////////////
// Construcción o destrucción de CEntornVGIView

CEntornVGIView::CEntornVGIView() noexcept
{
	// TODO: agregar aquí el código de construcción

	// -------- Entorn VGI: Inicialització de les variables globals de CEntornVGIView --------------

		//m_hRC = NULL;	m_hrc = NULL;	m_pDC = NULL;	saveParent = NULL;

	int i = 0;

	// Generador propi de la vista: no depen de cap fitxer extern del projecte.
	m_generadorAngularBreak.seed(static_cast<std::mt19937::result_type>(
		GetTickCount64() ^ static_cast<ULONGLONG>(reinterpret_cast<ULONG_PTR>(this))));

	// Entorn VGI: Variables de control per Menú CÀMERA: Esfèrica, Navega, Mòbil, Zoom, Satelit, Polars... 
	camera = CAM_ESFERICA;
	mobil = true;	zzoom = true;		zzoomO = false;		satelit = false;

	// Entorn VGI: Variables de control de l'opció CAMERA->ESFÈRICA?
	OPV.R = 15.0;		OPV.alfa = 0.0;		OPV.beta = 0.0;	// Origen PV en esfèriques
	Vis_Polar = POLARZ;
	ViewMatrix = glm::mat4(1.0);		// Inicialitzar a identitat

	// Entorn VGI: Variables de control de l'opció CÀMERA->NAVEGA?
	n[0] = 0.0;			n[1] = 0.0;			n[2] = 0.0;
	opvN.x = 10.0;		opvN.y = 0.0;		opvN.z = 0.0;
	angleZ = 0.0;

	// Entorn VGI: Variables de control de l'opció CAMERA->GEODE?
	OPV_G.R = 15.0;		OPV_G.alfa = 0.0;	OPV_G.beta = 0.0;	// Origen PV en esfèriques per a Camera_Geode

	// Entorn VGI: Variables de control per Menú VISTA: Pantalla Completa, Pan, dibuixar eixos i grids
	fullscreen = false;
	pan = false;
	eixos = true;	eixos_programID = 0;  eixos_Id = 0;
	sw_grid = false;
	grid.x = false;		grid.y = false;		grid.z = false;		grid.w = false;
	hgrid.x = 0.0;		hgrid.y = 0.0;		hgrid.z = 0.0;		hgrid.w = 0.0;

	// Entorn VGI: Variables opció VISTA->PAN?
	fact_pan = 1;
	tr_cpv.x = 0;	tr_cpv.y = 0;	tr_cpv.z = 0;		tr_cpvF.x = 0;	tr_cpvF.y = 0;	tr_cpvF.z = 0;

	// Entorn VGI: Variables de control per les opcions de menú PROJECCIÓ, OBJECTE
	projeccio = CAP;	//projeccio = PERSPECT;
	ProjectionMatrix = glm::mat4(1.0);	// Inicialitzar a identitat
	objecte = CAP;		// objecte = TETERA;

	// Entorn VGI: Variables de control Skybox Cube
	SkyBoxCube = false;		skC_programID = 0;		//shader_SkyBoxC = NULL
	skC_VAOID.vaoId = 0;	skC_VAOID.vboId = 0;	skC_VAOID.nVertexs = 0;
	cubemapTexture = 0;		//shaderSkyBox = NULL;

	// Entorn VGI: Variables de control del menú TRANSFORMA
	transf = false;		trasl = false;		rota = false;		escal = false;
	fact_Tras = 1;		fact_Rota = 90;
	TG.VTras.x = 0.0;	TG.VTras.y = 0.0;	TG.VTras.z = 0;	TGF.VTras.x = 0.0;	TGF.VTras.y = 0.0;	TGF.VTras.z = 0;
	TG.VRota.x = 0;		TG.VRota.y = 0;		TG.VRota.z = 0;	TGF.VRota.x = 0;	TGF.VRota.y = 0;	TGF.VRota.z = 0;
	TG.VScal.x = 1;		TG.VScal.y = 1;		TG.VScal.z = 1;	TGF.VScal.x = 1;	TGF.VScal.y = 1;	TGF.VScal.z = 1;
	transX = false;		transY = false;		transZ = false;
	GTMatrix = glm::mat4(1.0);		// Inicialitzar a identitat

	// Entorn VGI: Variables de control per les opcions de menú OCULTACIONS
	front_faces = true;	test_vis = false;	oculta = false;

	// Entorn VGI: Variables de control del menú ILUMINACIÓ
	ifixe = false;					ilum2sides = false;				ilumina = FILFERROS;
	// Reflexions actives: Ambient [1], Difusa [2] i Especular [3]. No actives: Emission [0]. 
	sw_material[0] = false;			sw_material[1] = true;			sw_material[2] = true;			sw_material[3] = true;	sw_material[4] = true;
	sw_material_old[0] = false;		sw_material_old[1] = true;		sw_material_old[2] = true;		sw_material_old[3] = true;	sw_material_old[4] = true;
	textura = false;				t_textura = CAP;				textura_map = true;
	for (i = 0; i < NUM_MAX_TEXTURES; i++) texturesID[i] = 0;
	tFlag_invert_Y = false;

	// ----------------- Entorn VGI: Variables de control del menú LLUMS
	// Entorn VGI: Inicialització variables Llums
	llum_ambient = true;
	for (i = 0; i < NUM_MAX_LLUMS; i++) llumGL[i].encesa = false;
	for (i = 0; i < NUM_MAX_LLUMS; i++) {
		llumGL[i].posicio.x = 0.0;		llumGL[i].posicio.y = 0.0;		llumGL[i].posicio.z = 0.0;		llumGL[i].posicio.w = 1.0;
		llumGL[i].difusa.r = 1.0f;		llumGL[i].difusa.g = 1.0f;		llumGL[i].difusa.b = 1.0f;		llumGL[i].difusa.a = 1.0f;
		llumGL[i].especular.r = 1.0f;	llumGL[i].especular.g = 1.0f;	llumGL[i].especular.b = 1.0f;	llumGL[i].especular.a = 1.0f;
		llumGL[i].atenuacio.a = 0.0;	llumGL[i].atenuacio.b = 0.0;	llumGL[i].atenuacio.c = 1.0;
		llumGL[i].restringida = false;
		llumGL[i].spotdirection.x = 0.0;	llumGL[i].spotdirection.y = 0.0;	llumGL[i].spotdirection.z = 0.0; llumGL[i].spotdirection.w = 0.0;
		llumGL[i].spotcoscutoff = 0.0;		llumGL[i].spotexponent = 0.0;
	}

	// ---------------- LLUM #0 - (+Z) no restringida, amb atenuació constant (a,b,c) = (0,0,1)
	// Posició de la font de llum (x,y,z)=(0,0,200):
	llumGL[0].posicio.x = 0.0;			llumGL[0].posicio.y = 0.0;			llumGL[0].posicio.z = 200.0;	llumGL[0].posicio.w = 1.0;

	// Intensitats difusa i especular de la font de llum (r,g,b) = (1,1,1):
	llumGL[0].difusa.r = 1.0f;			llumGL[0].difusa.g = 1.0f;			llumGL[0].difusa.b = 1.0f;		llumGL[0].difusa.a = 1.0f;
	llumGL[0].especular.r = 1.0f;		llumGL[0].especular.g = 1.0f;		llumGL[0].especular.b = 1.0f;	llumGL[0].especular.a = 1.0f;

	// Coeficients factor atenuació f_att=1/(ad2+bd+c). Llum sense atenuació per distància (a,b,c)=(0,0,1):
	llumGL[0].atenuacio.a = 0.0;		llumGL[0].atenuacio.b = 0.0;		llumGL[0].atenuacio.c = 1.0;

	// Paràmetres font de llum restringida:
	llumGL[0].restringida = false;
	llumGL[0].spotdirection.x = 0.0;	llumGL[0].spotdirection.y = 0.0;	llumGL[0].spotdirection.z = -1.0;
	llumGL[0].spotcoscutoff = cos(25.0 * PI / 180);		llumGL[0].spotexponent = 1.0;		// llumGL[0].spotexponent = 45.0; Model de Warn (10, 500)

	// Activació font de llum: ENCESA
	llumGL[0].encesa = true;

	// ---------------- LLUM #1 - (+X) no restringida, amb atenuació constant (a,b,c) = (0,0,1)
	// Posició de la font de llum (x,y,z)=(75,0,0):
	llumGL[1].posicio.x = 75.0;			llumGL[1].posicio.y = 0.0;			llumGL[1].posicio.z = 0.0;		llumGL[1].posicio.w = 1.0;

	// Intensitats difusa i especular de la font de llum (r,g,b) = (1,1,1):
	llumGL[1].difusa.r = 1.0f;			llumGL[1].difusa.g = 1.0f;			llumGL[1].difusa.b = 1.0f;		llumGL[1].difusa.a = 1.0f;
	llumGL[1].especular.r = 1.0f;		llumGL[1].especular.g = 1.0f;		llumGL[1].especular.b = 1.0f;	llumGL[1].especular.a = 1.0f;

	// Coeficients factor atenuació f_att=1/(ad2+bd+c). Llum sense atenuació per distància (a,b,c)=(0,0,1):
	llumGL[1].atenuacio.a = 0.0;		llumGL[1].atenuacio.b = 0.0;		llumGL[1].atenuacio.c = 1.0;

	// Paràmetres font de llum restringida:
	llumGL[1].restringida = false;
	llumGL[1].spotdirection.x = 0.0;	llumGL[1].spotdirection.y = 0.0;	llumGL[1].spotdirection.z = 0.0;
	llumGL[1].spotcoscutoff = 0.0;		llumGL[1].spotexponent = 0.0;

	// Activació font de llum: APAGADA
	llumGL[1].encesa = false;

	// ---------------- LLUM #2 - (+Y) no restringida, amb atenuació constant (a,b,c) = (0,0,1)
	// Posició de la font de llum (x,y,z)=(0,75,0):
	llumGL[2].posicio.x = 0.0;			llumGL[2].posicio.y = 75.0;			llumGL[2].posicio.z = 0.0;		llumGL[2].posicio.w = 1.0;

	// Intensitats difusa i especular de la font de llum (r,g,b) = (1,1,1):
	llumGL[2].difusa.r = 1.0f;			llumGL[2].difusa.g = 1.0f;			llumGL[2].difusa.b = 1.0f;		llumGL[2].difusa.a = 1.0f;
	llumGL[2].especular.r = 1.0f;		llumGL[2].especular.b = 1.0f;		llumGL[2].especular.b = 1.0f;	llumGL[2].especular.a = 1.0f;

	// Coeficients factor atenuació f_att=1/(ad2+bd+c). Llum amb atenuació per distància (a,b,c)=(0,0.025,1):
	llumGL[2].atenuacio.a = 0.0;		llumGL[2].atenuacio.b = 0.0;		llumGL[2].atenuacio.c = 1.0;

	// Paràmetres font de llum restringida:
	llumGL[2].restringida = false;
	llumGL[2].spotdirection.x = 0.0;	llumGL[2].spotdirection.y = -1.0;	llumGL[2].spotdirection.z = 0.0;
	llumGL[2].spotcoscutoff = cos(2.5 * PI / 180);							llumGL[2].spotexponent = 1.0;

	// Activació font de llum: APAGADA
	llumGL[2].encesa = false;

	// ---------------- LLUM #3 - (Z=Y=X), restringida amb 25 graus obertura i exponent 45, amb atenuació constant (a,b,c) = (0,0,1)
	// Posició de la font de llum (x,y,z)=(75,75,75):
	llumGL[3].posicio.x = 75.0;			llumGL[3].posicio.y = 75.0;			llumGL[3].posicio.z = 75.0;		llumGL[3].posicio.w = 1.0;

	// Intensitats difusa i especular de la font de llum (r,g,b) = (0,1,0):
	llumGL[3].difusa.r = 0.0f;			llumGL[2].difusa.g = 1.0f;			llumGL[3].difusa.b = 0.0f;		llumGL[3].difusa.a = 1.0f;
	llumGL[3].especular.r = 0.0f;		llumGL[2].especular.g = 1.0f;		llumGL[3].especular.b = 0.0f;	llumGL[3].especular.a = 1.0f;

	// Coeficients factor atenuació f_att=1/(ad2+bd+c). Llum sense atenuació per distància (a,b,c)=(0,0,1):
	llumGL[3].atenuacio.a = 0.0;		llumGL[3].atenuacio.b = 0.0;		llumGL[3].atenuacio.c = 1.0;

	// Paràmetres font de llum restringida:
	llumGL[3].restringida = true;
	llumGL[3].spotdirection.x = -1.0;	llumGL[3].spotdirection.y = -1.0;	llumGL[3].spotdirection.z = -1.0;
	llumGL[3].spotcoscutoff = cos(25.0 * PI / 180);							llumGL[3].spotexponent = 45.0;

	// Activació font de llum: APAGADA
	llumGL[3].encesa = false;

	// ---------------- LLUM #4 - (-Z), no restringida, amb atenuació constant (a,b,c) = (0,0,1)
	// Posició de la font de llum (x,y,z)=(0,0,-75):
	llumGL[4].posicio.x = 0.0;			llumGL[4].posicio.y = 0.0;			llumGL[4].posicio.z = -75.0;	llumGL[4].posicio.w = 1.0;

	// Intensitats difusa i especular de la font de llum (r,g,b) = (1,1,1):
	llumGL[4].difusa.r = 1.0f;			llumGL[4].difusa.g = 1.0f;			llumGL[4].difusa.b = 1.0f;		llumGL[4].difusa.a = 1.0f;
	llumGL[4].especular.r = 1.0f;		llumGL[4].especular.g = 1.0f;		llumGL[4].especular.b = 1.0f;	llumGL[4].especular.a = 1.0f;

	// Coeficients factor atenuació f_att=1/(ad2+bd+c). Llum sense atenuació per distància (a,b,c)=(0,0,1):
	llumGL[4].atenuacio.a = 0.0;		llumGL[4].atenuacio.b = 0.0;		llumGL[4].atenuacio.c = 1.0;

	// Paràmetres font de llum restringida:
	llumGL[4].restringida = false;
	llumGL[4].spotdirection.x = 0.0;	llumGL[4].spotdirection.y = 0.0;	llumGL[4].spotdirection.z = -1.0;
	llumGL[4].spotcoscutoff = cos(5 * PI / 180);							llumGL[4].spotexponent = 30.0;

	// Activació font de llum: APAGADA
	llumGL[4].encesa = false;

	// ---------------- LLUM #5 - (-X,-Y,-Z), direccional, no restringida, amb atenuació constant (a,b,c) = (0,0,1)
	// Vector de la font de llum direccional (x,y,z)=(-1,-1,-1):
	llumGL[5].posicio.x = -1.0;			llumGL[5].posicio.y = -1.0;			llumGL[5].posicio.z = -1.0;		llumGL[5].posicio.w = 0.0;

	// Intensitats difusa i especular de la font de llum (r,g,b) = (1,0,1):
	llumGL[5].difusa.r = 1.0f;			llumGL[5].difusa.g = 0.0f;			llumGL[5].difusa.b = 1.0f;		llumGL[5].difusa.a = 1.0f;
	llumGL[5].especular.r = 1.0f;		llumGL[5].especular.g = 0.0f;		llumGL[5].especular.b = 1.0f;	llumGL[5].especular.a = 1.0f;

	// Coeficients factor atenuació f_att=1/(ad2+bd+c). Llum sense atenuació per distància (a,b,c)=(0,0,1):
	llumGL[5].atenuacio.a = 0.0;		llumGL[5].atenuacio.b = 0.0;		llumGL[5].atenuacio.c = 1.0;

	// Paràmetres font de llum restringida:
	llumGL[5].restringida = false;
	llumGL[5].spotdirection.x = 0.0;	llumGL[5].spotdirection.y = 0.0;	llumGL[5].spotdirection.z = 0.0;
	llumGL[5].spotcoscutoff = 0.0;		llumGL[5].spotexponent = 0.0;

	// Activació font de llum: APAGADA
	llumGL[5].encesa = false;

	// ---------------- LLUM #6 - Llum Vaixell, configurada a la funció vaixell() en escena.cpp.
	// Posició de la font de llum (x,y,z)=(-75,75,75):
	llumGL[6].posicio.x = -75.0;		llumGL[6].posicio.y = 75.0;			llumGL[6].posicio.z = 75.0;		llumGL[6].posicio.w = 1.0;

	// Intensitats difusa i especular de la font de llum (r,g,b) = (1,0,0):
	llumGL[6].difusa.r = 1.0f;			llumGL[6].difusa.g = 0.0f;			llumGL[6].difusa.b = 0.0f;		llumGL[6].difusa.a = 1.0f;
	llumGL[6].especular.r = 1.0f;		llumGL[6].especular.g = 0.0f;		llumGL[6].especular.b = 0.0f;	llumGL[6].especular.a = 1;

	// Coeficients factor atenuació f_att=1/(ad2+bd+c). Llum sense atenuació per distància (a,b,c)=(0,0,1):
	llumGL[6].atenuacio.a = 0.0;		llumGL[6].atenuacio.b = 0.0;		llumGL[6].atenuacio.c = 1.0;

	// Paràmetres font de llum restringida:
	llumGL[6].restringida = true;
	llumGL[6].spotdirection.x = 1.0;	llumGL[6].spotdirection.y = -1.0;	llumGL[6].spotdirection.z = -1.0;
	llumGL[6].spotcoscutoff = sqrt(2.0) / 2.0;		llumGL[6].spotexponent = 10.0;

	// Activació font de llum: APAGADA
	llumGL[6].encesa = false;

	// ---------------- LLUM #7 - Llum Far, configurada a la funció faro() en escena.cpp.
	// Posició de la font de llum (x,y,z)=(50,50,-50), però cap posició definida, definida en funció faro() en escena.cpp:
	llumGL[7].posicio.x = 50.0;			llumGL[7].posicio.y = 50.0;			llumGL[7].posicio.z = -50.0;	llumGL[7].posicio.w = 1.0;

	// Intensitats difusa i especular de la font de llum (r,g,b) = (0,1,1):
	llumGL[7].difusa.r = 0.0f;			llumGL[7].difusa.g = 1.0f;			llumGL[7].difusa.b = 1.0f;		llumGL[7].difusa.a = 1.0f;
	llumGL[7].especular.r = 0.0f;		llumGL[7].especular.g = 1.0f;		llumGL[7].especular.b = 1.0f;	llumGL[7].especular.a = 1;

	// Coeficients factor atenuació f_att=1/(ad2+bd+c). Llum sense atenuació per distància (a,b,c)=(0,0,1):
	llumGL[7].atenuacio.a = 0.0;		llumGL[7].atenuacio.b = 0.0;		llumGL[7].atenuacio.c = 1.0;

	// Paràmetres font de llum restringida:
	llumGL[7].restringida = true;
	llumGL[7].spotdirection.x = -1.0;	llumGL[7].spotdirection.y = -1.0;	llumGL[7].spotdirection.z = 1.0;
	llumGL[7].spotcoscutoff = 0.5;		llumGL[7].spotexponent = 5.0;

	// Activació font de llum: APAGADA
	llumGL[7].encesa = false;
	// ---------------- FI DEFINICIÓ LLUMS
	sw_llambient = false;
	col_llambient.r = 1.0;	col_llambient.g = 1.0;	col_llambient.b = 1.0; col_llambient.a = 1.0;

	// Entorn VGI: Variables de control del menú SHADERS		
	shader = CAP_SHADER;		shader_programID = 0;	// shaderLighting = NULL;

	// Entorn VGI: Variables de control dels botons de mouse
	m_PosEAvall = (0, 0);		m_PosDAvall = (0, 0);
	m_ButoEAvall = false;		m_ButoDAvall = false;
	m_EsfeEAvall.R = 0.0;		m_EsfeEAvall.alfa = 0.0;		m_EsfeEAvall.beta = 0.0;
	m_EsfeIncEAvall.R = 0.0;	m_EsfeIncEAvall.alfa = 0.0;		m_EsfeIncEAvall.beta = 0.0;

	// Entorn VGI: Variables que controlen paràmetres visualització: Mides finestra Windows i PV (càmera)
	w = 0;				h = 0;								// Mides finestra
	w_old = 0;			h_old = 0;							// Copia mides finestre per a FullScreen

	// Entorn VGI: Color de fons i de l'objecte
	fonsR = true;		fonsG = true;		fonsB = true;
	c_fons.r = 0.0;		c_fons.g = 0.0;		c_fons.b = 0.0;
	sw_color = false;
	col_obj.r = 1.0;	col_obj.g = 1.0;	col_obj.b = 1.0;		col_obj.a = 1.0;

	// Entorn VGI: Objecte OBJ
	ObOBJ = NULL;
	vao_OBJ.vaoId = 0;		vao_OBJ.vboId = 0;		vao_OBJ.eboId = 0;	vao_OBJ.nVertexs = 0;	vao_OBJ.nIndices = 0;

	// Entorn VGI: OBJECTE --> Corbes Bezier, BSpline, Catmull-Rom i Loxodroma
	npts_T = 0;
	for (i = 0; i < MAX_PATCH_CORBA; i = i++)
	{
		PC_t[i].x = 0.0;
		PC_t[i].y = 0.0;
		PC_t[i].z = 0.0;
	}
	pas_Corba = PAS_BSPLINE;	pas_CS = PAS_BSPLINE;
	sw_Punts_Control = false;

	// TRIEDRE DE FRENET / DARBOUX: VT: vector Tangent, VNP: Vector Normal Principal, VBN: vector BiNormal
	dibuixa_TriedreFrenet = false;		dibuixa_TriedreDarboux = false;
	VT = { 0.0, 0.0, 1.0 };				VNP = { 1.0, 0.0, 0.0 };			VBN = { 0.0, 1.0, 0.0 };

	// Entorn VGI: Variables del Timer
	t = 0;			anima = false;

	// Entorn VGI : QUATERNIONS: Animació de cossos rígids per QUATERNIONS
	animaQ = false;		rotaQ = false;
	/*
		for (i = 0; i < MAX_KEYFRAMES_Q; i++)
		{
			keyf_Rota[i].x = 0.0f;	keyf_Rota[i].y = 0.0f;	keyf_Rota[i].z = 0.0f;
			//			keyf_Tras[i].x = 0.0f;	keyf_Tras[i].y = 0.0f;	keyf_Tras[i].z = 0.0f;
			keyf_Scal[i].x = 1.0f;	keyf_Scal[i].y = 1.0f;	keyf_Scal[i].z = 1.0f;
			keyf_Quat[i].w = 0.0f;	keyf_Quat[i].y = 0.0f;	keyf_Quat[i].y = 0.0f; keyf_Quat[i].z = 0.0f;
		}
		keyf_Tras[0].x = 10.0f;		keyf_Tras[0].y = -20.0f;	keyf_Tras[0].z = 30.0f;
		keyf_Tras[1].x = 0.0f;		keyf_Tras[1].y = 0.0f;		keyf_Tras[1].z = 0.0f;
		keyf_Tras[2].x = -10.0f;	keyf_Tras[2].y = 20.0f;		keyf_Tras[2].z = 30.0f;
		eix_Rota.x = 0;		eix_Rota.y = 0;		eix_Rota.z = 0;		angle_Rota = 0;
		for (i = 0; i < 16; i++) QMatrix[i] = 0;	QMatrix[0] = QMatrix[5] = QMatrix[10] = QMatrix[15] = 1.0;
		int_Tras.x = 0;		int_Tras.y = 0;		int_Tras.z = 0;
		int_Scal.x = 1;		int_Scal.y = 1;		int_Scal.z = 1;
		np_InQ = 0;
		keyf_RotaI.x = 0.0;	keyf_RotaI.y = 0.0; keyf_RotaI.z = 0.0;
		keyf_RotaF.x = 0.0;	keyf_RotaF.y = 0.0; keyf_RotaF.z = 0.0;
		keyf_RotaT.x = 0.0;	keyf_RotaT.y = 0.0; keyf_RotaT.z = 0.0;
		qI.w = 1.0;			qI.x = 0.0;				qI.y = 0.0;				qI.z = 0.0;
		qF.w = 1.0;			qF.x = 0.0;				qF.y = 0.0;				qF.z = 0.0;
		qT.w = 1.0;			qT.x = 0.0;				qT.y = 0.0;				qT.z = 0.0;
		qT_L.w = 1.0;		qT_L.x = 0.0;			qT_L.y = 0.0;			qT_L.z = 0.0;
		qT_S.w = 1.0;		qT_S.x = 0.0;			qT_S.y = 0.0;			qT_S.z = 0.0;
		qI_E.w = 1.0;		qI_E.x = 0.0;			qI_E.y = 0.0;			qI_E.z = 0.0;
		qF_E.w = 1.0;		qF_E.x = 0.0;			qF_E.y = 0.0;			qF_E.z = 0.0;
		qT_E.w = 1.0;		qT_E.x = 0.0;			qT_E.y = 0.0;			qT_E.z = 0.0;
		lerp = false;		slerp = false;
	*/

	// Entorn VGI: Variables de l'objecte FRACTAL
	t_fractal = CAP;	soroll = 'C';
	pas = 64;			pas_ini = 64;
	sw_il = true;		palcolFractal = false;
	/*
		zzoomF = false;		paletaFractal = CAP_PALETA;
		vaoFractal.vaoId = 0;		vaoFractal.vboId = 0;		vaoFractal.nVertexs = 0;
		vaoMar.vaoId = 0;			vaoMar.vboId = 0;			vaoMar.nVertexs = 0;
	*/

	// Entorn VGI: ROBOT ARTICULAT
	animaR = false;		sw_robot = false;	sh_rmov = false;
	/*
		angles_R[0] = 0.0;	angles_R[1] = 0.0;
		angles_R[2] = 0.0;	angles_R[3] = 0.0;	angles_R[4] = 0.0;
		angles_R[5] = 0.0;
		sh_rmov = true;

		pos_RI[0] = 0.0;		pos_RI[1] = 0.0;
		pos_RI[2] = 0.0;		pos_RI[3] = 0.0;		pos_RI[4] = 0.0;
		pos_RI[5] = 0.0;

		pos_RF[0] = 0.0;		pos_RF[1] = 0.0;
		pos_RF[2] = 0.0;		pos_RF[3] = 0.0;		pos_RF[4] = 0.0;
		pos_RF[5] = 0.0;

		for (i = 0; i < MAX_KEYFRAMES; i = i++)
			for (j = 0; j < 6; j = j++)		keyf_R[i][j] = 0.0f;
		np_In = 0;				num_frame = 0;			incr_frame = 1.0;
	*/

	// Entorn VGI: FPS
	beginFrame = 0;		endFrame = 0;	deltaTime = 0;
	frames = 0;
	frameRate = 30;		averageFrameTimeMilliseconds = 33.333;	fps = 0;

	// Entorn VGI: Altres variables
	mida = 1.0;			nom = "";		buffer = "";

	// Entorn VGI: // Inicialtzar llista de VAO'S.
	initVAOList();

	// Entorn VGI: Definir desplegable per a Full Screen
	ContextMenu = new CMenu();
	if (!ContextMenu->LoadMenu(IDR_MENU_WINDOW))	AfxMessageBox(_T("Fail to create context menu"));
	//CMenu ContextMenu;
	//if (!ContextMenu.LoadMenu(IDR_MENU_WINDOW))	AfxMessageBox(_T("Fail to create context menu"));
}

CEntornVGIView::~CEntornVGIView()
{
}

BOOL CEntornVGIView::PreCreateWindow(CREATESTRUCT& cs)
{
	// TODO: modificar aquí la clase Window o los estilos cambiando
	//  CREATESTRUCT cs

	// An OpenGL window must be created with the following flags and must not
	// include CS_PARENTDC for the class style.
	cs.style |= WS_CLIPSIBLINGS | WS_CLIPCHILDREN;

	return CView::PreCreateWindow(cs);
}


/////////////////////////////////////////////////////////////////////////////
// Impresión de CEntornVGIView

void CEntornVGIView::OnFilePrintPreview()
{
#ifndef SHARED_HANDLERS
	AFXPrintPreview(this);
#endif
}

BOOL CEntornVGIView::OnPreparePrinting(CPrintInfo* pInfo)
{
	// Preparación predeterminada
	return DoPreparePrinting(pInfo);
}

void CEntornVGIView::OnBeginPrinting(CDC* /*pDC*/, CPrintInfo* /*pInfo*/)
{
	// TODO: agregar inicialización adicional antes de imprimir
}

void CEntornVGIView::OnEndPrinting(CDC* /*pDC*/, CPrintInfo* /*pInfo*/)
{
	// TODO: agregar limpieza después de imprimir
}

void CEntornVGIView::OnContextMenu(CWnd* /* pWnd */, CPoint point)
{
#ifndef SHARED_HANDLERS
	theApp.GetContextMenuManager()->ShowPopupMenu(IDR_POPUP_EDIT, point.x, point.y, this, TRUE);
#endif
}



/////////////////////////////////////////////////////////////////////////////
// Diagnósticos de CEntornVGIView

#ifdef _DEBUG
void CEntornVGIView::AssertValid() const
{
	CView::AssertValid();
}

void CEntornVGIView::Dump(CDumpContext& dc) const
{
	CView::Dump(dc);
}

CEntornVGIDoc* CEntornVGIView::GetDocument() const // La versión de no depuración está alineada
{
	ASSERT(m_pDocument->IsKindOf(RUNTIME_CLASS(CEntornVGIDoc)));
	return (CEntornVGIDoc*)m_pDocument;
}
#endif //_DEBUG



////////////////////////////////////////////////////////////////////////////////////////
// Controladores de mensajes de CEntornVGIView

int CEntornVGIView::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (CView::OnCreate(lpCreateStruct) == -1)
		return -1;

	// TODO:  Agregue aquí su código de creación especializado

	// Entorn VGI: Creació del context OpenGL

	m_pDC = new CClientDC(this);

	PIXELFORMATDESCRIPTOR pfd;
	memset(&pfd, 0, sizeof(PIXELFORMATDESCRIPTOR));
	pfd.nSize = sizeof(PIXELFORMATDESCRIPTOR);
	pfd.nVersion = 1;
	pfd.dwFlags = PFD_DOUBLEBUFFER | PFD_SUPPORT_OPENGL | PFD_DRAW_TO_WINDOW;
	pfd.iPixelType = PFD_TYPE_RGBA;
	pfd.cColorBits = 32;
	pfd.cDepthBits = 24;
	pfd.iLayerType = PFD_MAIN_PLANE;

	// Entorn VGI: Format del pixel que millor s'ajusti al descrit en pfd
		//int nPixelFormat = ChoosePixelFormat(pDC->m_hDC, &pfd);
	int nPixelFormat = ChoosePixelFormat(m_pDC->GetSafeHdc(), &pfd);

	if (!nPixelFormat)
	{
		::MessageBoxW(NULL, L"Error en SetPixelFormat", L"Error", MB_OK | MB_ICONERROR);
		PostQuitMessage(0);		// This sends a message telling the program to quit
		return false;
	}

	// Activació format pixel per al contexte dispositiu
		//BOOL bResult = SetPixelFormat(pDC->m_hDC, nPixelFormat, &pfd);
	BOOL bResult = SetPixelFormat(m_pDC->GetSafeHdc(), nPixelFormat, &pfd);

	if (!bResult)
	{
		::MessageBoxW(NULL, L"Error en SetPixelFormat", L"Error", MB_OK | MB_ICONERROR);
		PostQuitMessage(0);		// This sends a message telling the program to quit
		return false;
	}

	// Entorn VGI: Creació contexte generació OpenGL
		// m_hRC=wglCreateContext(m_hDC);
	m_hRC = wglCreateContext(m_pDC->GetSafeHdc());
	if (!m_hRC)
	{
		::MessageBoxW(NULL, L"Error en GL Rendering Context", L"Error", MB_OK | MB_ICONERROR);
		PostQuitMessage(0);		// This sends a message telling the program to quit
		return false;
	}

	// OPENGL 2.0 - OPENGL 3.0 **********************************************************
		// --- OpenGL 3.x ---
	HGLRC tempContext = wglCreateContext(m_pDC->GetSafeHdc());
	wglMakeCurrent(m_pDC->GetSafeHdc(), tempContext);

	//Get access to modern OpenGL functionality from this old style context.
	glewExperimental = GL_TRUE;
	if (GLEW_OK != glewInit())
	{
		AfxMessageBox(_T("GLEW could not be initialized!"));
		return FALSE;
	}

	//InitAPI();

	int major, minor;
	// Xifra Alta de la versió (per a 4.6, major=4)
	// Xifra baixa de la versió (per a 4.6, minor=6)
	GetGLVersion(&major, &minor);

	if (major < 3 || (major == 3 && minor < 2))
		AfxMessageBox(_T("INFO: OpenGL 3.2 is not supported!. Exit\n"));
	//	else 
	//		AfxMessageBox(_T("OpenGL 3.2 is supported!. Proceed"));

	//	if (glewIsExtensionSupported("GLEW_ARB_vertex_shader"))
	//	AfxMessageBox(_T("INFO: GLEW_ARB_vertex_shader supported, proceeding\n"));
	//	else AfxMessageBox(_T("INFO: GLEW_ARB_vertex_shader NOT supported, proceeding\n"));
	//
	//	if (glewIsExtensionSupported("GLEW_ARB_fragment_shader"))
	//	AfxMessageBox(_T("INFO: GLEW_ARB_fragment_shader supported, proceeding\n"));
	//	else AfxMessageBox(_T("INFO: GLEW_ARB_fragment_shader NOT supported, proceeding\n"));
	//
	if (glewIsSupported("GL_VERSION_4_3")) //(GLEW_VERSION_4_3)
	{
	} //AfxMessageBox(_T("INFO: OpenGL 4.3 supported!. Proceed\n"));
	else
	{
		AfxMessageBox(_T("INFO: GLEW OpenGL 4.3 not supported!. Exit\n"));
		//return EXIT_FAILURE;
	}

	int attribs[] =
	{
		WGL_CONTEXT_MAJOR_VERSION_ARB, major,
		WGL_CONTEXT_MINOR_VERSION_ARB, minor,
		WGL_CONTEXT_FLAGS_ARB, WGL_CONTEXT_FORWARD_COMPATIBLE_BIT_ARB | WGL_CONTEXT_DEBUG_BIT_ARB,
		WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_CORE_PROFILE_BIT_ARB, //0x9126 , 0x00000001,
		0
	};

	PFNWGLCREATECONTEXTATTRIBSARBPROC wglCreateContextAttribsARB = NULL;
	wglCreateContextAttribsARB = (PFNWGLCREATECONTEXTATTRIBSARBPROC)wglGetProcAddress("wglCreateContextAttribsARB");
	if (wglCreateContextAttribsARB != NULL)
	{
		m_hrc = wglCreateContextAttribsARB(m_pDC->GetSafeHdc(), 0, attribs);
	}

	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hrc);

	// Entorn VGI: Inicialització de funcions de shaders per a OpenGL 4.6
	InitAPI();

	wglMakeCurrent(NULL, NULL);
	wglDeleteContext(tempContext);

	if (!m_hrc)
	{
		AfxMessageBox(_T("INFO: Context OpenGL is not created!"));
		return false;
	}

	// Entorn VGI: Activació el contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);

	// ------------ - Entorn VGI : Enable OpenGL debug context if context allows for DEBUG CONTEXT (GL 4.6)
	if (GLEW_VERSION_4_6)
	{
		GLint flags;
		glGetIntegerv(GL_CONTEXT_FLAGS, &flags);
		if (flags & GL_CONTEXT_FLAG_DEBUG_BIT)
		{
			glEnable(GL_DEBUG_OUTPUT);
			glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS); // makes sure errors are displayed synchronously
			glDebugMessageCallback((GLDEBUGPROC)wglGetProcAddress("glDebugOutput"), nullptr);
			glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DONT_CARE, 0, nullptr, GL_TRUE);
		}
	}

	// ------------ - Entorn VGI : To verify that the driver supports at least one shader binary format (GL4.6)
	GLboolean shader_compiler = 0;
	glGetBooleanv(GL_SHADER_COMPILER, &shader_compiler);
	if (shader_compiler == GL_FALSE) {
		AfxMessageBox(_T("INFO: Shader compilation NOT supported"));
		//exit(EXIT_FAILURE);
	}

	GLint program_formats = 0;
	glGetIntegerv(GL_NUM_PROGRAM_BINARY_FORMATS, &program_formats);
	if (program_formats < 1) {
		AfxMessageBox(_T("INFO: Program binary loading NOT supported.\n"));
		//exit(EXIT_FAILURE);
	}

	GLint shader_formats = 0;
	glGetIntegerv(GL_NUM_SHADER_BINARY_FORMATS, &shader_formats);
	if (shader_formats < 1) {	//AfxMessageBox(_T("INFO: Shader binary loading NOT supported.\n"));
		//exit(EXIT_FAILURE);
	}

	// Entorn VGI: Desactivació el contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	return 0;
	//return true;
}



void CEntornVGIView::InitAPI()
{
	/*	Vendor, Renderer, Version, Shading Laguage Version i Extensions suportades per la placa gràfica gravades en fitxer extensions.txt
		CString nomf;
		nomf = "extensions.txt";
		char *nomfitxer = CString2Char(nomf);
		char* str = (char*)glGetString(GL_VENDOR);
		FILE* f = fopen(nomfitxer, "w");
		if(f)	{	fprintf(f,"VENDOR: %s\n",str);
					str = (char*)glGetString(GL_RENDERER);
					fprintf(f, "RENDERER: %s\n", str);
					str = (char*)glGetString(GL_VERSION);
					fprintf(f, "VERSION: %s\n", str);
					str = (char*)glGetString(GL_SHADING_LANGUAGE_VERSION);
					fprintf(f, "SHADING_LANGUAGE_VERSION: %s\n", str);
					str = (char*)glGetString(GL_EXTENSIONS);
					fprintf(f, "EXTENSIONS: %s\n", str);
					fclose(f);
				}
		*/

		// Program
	glCreateProgram = (PFNGLCREATEPROGRAMPROC)wglGetProcAddress("glCreateProgram");
	glDeleteProgram = (PFNGLDELETEPROGRAMPROC)wglGetProcAddress("glDeleteProgram");
	glUseProgram = (PFNGLUSEPROGRAMPROC)wglGetProcAddress("glUseProgram");
	glAttachShader = (PFNGLATTACHSHADERPROC)wglGetProcAddress("glAttachShader");
	glDetachShader = (PFNGLDETACHSHADERPROC)wglGetProcAddress("glDetachShader");
	glLinkProgram = (PFNGLLINKPROGRAMPROC)wglGetProcAddress("glLinkProgram");
	glGetProgramiv = (PFNGLGETPROGRAMIVPROC)wglGetProcAddress("glGetProgramiv");
	glGetShaderInfoLog = (PFNGLGETSHADERINFOLOGPROC)wglGetProcAddress("glGetShaderInfoLog");
	glGetUniformLocation = (PFNGLGETUNIFORMLOCATIONPROC)wglGetProcAddress("glGetUniformLocation");
	glUniform1i = (PFNGLUNIFORM1IPROC)wglGetProcAddress("glUniform1i");
	glUniform1iv = (PFNGLUNIFORM1IVPROC)wglGetProcAddress("glUniform1iv");
	glUniform2iv = (PFNGLUNIFORM2IVPROC)wglGetProcAddress("glUniform2iv");
	glUniform3iv = (PFNGLUNIFORM3IVPROC)wglGetProcAddress("glUniform3iv");
	glUniform4iv = (PFNGLUNIFORM4IVPROC)wglGetProcAddress("glUniform4iv");
	glUniform1f = (PFNGLUNIFORM1FPROC)wglGetProcAddress("glUniform1f");
	glUniform1fv = (PFNGLUNIFORM1FVPROC)wglGetProcAddress("glUniform1fv");
	glUniform2fv = (PFNGLUNIFORM2FVPROC)wglGetProcAddress("glUniform2fv");
	glUniform3fv = (PFNGLUNIFORM3FVPROC)wglGetProcAddress("glUniform3fv");
	glUniform4fv = (PFNGLUNIFORM4FVPROC)wglGetProcAddress("glUniform4fv");
	glUniformMatrix4fv = (PFNGLUNIFORMMATRIX4FVPROC)wglGetProcAddress("glUniformMatrix4fv");
	glGetAttribLocation = (PFNGLGETATTRIBLOCATIONPROC)wglGetProcAddress("glGetAttribLocation");
	glVertexAttrib1f = (PFNGLVERTEXATTRIB1FPROC)wglGetProcAddress("glVertexAttrib1f");
	glVertexAttrib1fv = (PFNGLVERTEXATTRIB1FVPROC)wglGetProcAddress("glVertexAttrib1fv");
	glVertexAttrib2fv = (PFNGLVERTEXATTRIB2FVPROC)wglGetProcAddress("glVertexAttrib2fv");
	glVertexAttrib3fv = (PFNGLVERTEXATTRIB3FVPROC)wglGetProcAddress("glVertexAttrib3fv");
	glVertexAttrib4fv = (PFNGLVERTEXATTRIB4FVPROC)wglGetProcAddress("glVertexAttrib4fv");
	glEnableVertexAttribArray = (PFNGLENABLEVERTEXATTRIBARRAYPROC)wglGetProcAddress("glEnableVertexAttribArray");
	glDisableVertexAttribArray = (PFNGLDISABLEVERTEXATTRIBARRAYPROC)wglGetProcAddress("glDisableVertexAttribArray");
	glBindAttribLocation = (PFNGLBINDATTRIBLOCATIONPROC)wglGetProcAddress("glBindAttribLocation");
	glGetActiveUniform = (PFNGLGETACTIVEUNIFORMPROC)wglGetProcAddress("glGetActiveUniform");

	// Shader
	glCreateShader = (PFNGLCREATESHADERPROC)wglGetProcAddress("glCreateShader");
	glDeleteShader = (PFNGLDELETESHADERPROC)wglGetProcAddress("glDeleteShader");
	glShaderSource = (PFNGLSHADERSOURCEPROC)wglGetProcAddress("glShaderSource");
	glCompileShader = (PFNGLCOMPILESHADERPROC)wglGetProcAddress("glCompileShader");
	glGetShaderiv = (PFNGLGETSHADERIVPROC)wglGetProcAddress("glGetShaderiv");

	// VAO
	glGenBuffers = (PFNGLGENBUFFERSPROC)wglGetProcAddress("glGenBuffers");
	glBindBuffer = (PFNGLBINDBUFFERPROC)wglGetProcAddress("glBindBuffer");
	glBufferData = (PFNGLBUFFERDATAPROC)wglGetProcAddress("glBufferData");
	glBufferSubData = (PFNGLBUFFERSUBDATAPROC)wglGetProcAddress("glBufferSubData");
	glDeleteBuffers = (PFNGLDELETEBUFFERSPROC)wglGetProcAddress("glDeleteBuffers");
	glVertexAttribPointer = (PFNGLVERTEXATTRIBPOINTERPROC)wglGetProcAddress("glVertexAttribPointer");
}

void CEntornVGIView::GetGLVersion(int* major, int* minor)
{
	// for all versions
	char* ver = (char*)glGetString(GL_VERSION); // ver = "3.2.0"

	*major = ver[0] - '0';
	if (*major >= 3)
	{
		// for GL 3.x
		glGetIntegerv(GL_MAJOR_VERSION, major);		// major = 3
		glGetIntegerv(GL_MINOR_VERSION, minor);		// minor = 2
	}
	else
	{
		*minor = ver[2] - '0';
	}

	// GLSL
	ver = (char*)glGetString(GL_SHADING_LANGUAGE_VERSION);	// 1.50 NVIDIA via Cg compiler
}

void APIENTRY glDebugOutput(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length,
	const GLchar* message, const void* userParam)
{
	if (id == 131169 || id == 131185 || id == 131218 || id == 131204) return; // ignore these non-significant error codes

	fprintf(stderr, "---------------\n");
	fprintf(stderr, "Debug message ( %3i %s \n", id, message);

	switch (source)
	{
	case GL_DEBUG_SOURCE_API:             fprintf(stderr, "Source: API \n"); break;
	case GL_DEBUG_SOURCE_WINDOW_SYSTEM:   fprintf(stderr, "Source: Window System \n"); break;
	case GL_DEBUG_SOURCE_SHADER_COMPILER: fprintf(stderr, "Source: Shader Compiler \n"); break;
	case GL_DEBUG_SOURCE_THIRD_PARTY:     fprintf(stderr, "Source: Third Party \n"); break;
	case GL_DEBUG_SOURCE_APPLICATION:     fprintf(stderr, "Source: Application \n"); break;
	case GL_DEBUG_SOURCE_OTHER:           fprintf(stderr, "Source: Other \n"); break;
	} //std::cout << std::endl;

	switch (type)
	{
	case GL_DEBUG_TYPE_ERROR:               fprintf(stderr, "Type: Error\n"); break;
	case GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR: fprintf(stderr, "Type: Deprecated Behaviour\n"); break;
	case GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR:  fprintf(stderr, "Type: Undefined Behaviour\n"); break;
	case GL_DEBUG_TYPE_PORTABILITY:         fprintf(stderr, "Type: Portability\n"); break;
	case GL_DEBUG_TYPE_PERFORMANCE:         fprintf(stderr, "Type: Performance\n"); break;
	case GL_DEBUG_TYPE_MARKER:              fprintf(stderr, "Type: Marker\n"); break;
	case GL_DEBUG_TYPE_PUSH_GROUP:          fprintf(stderr, "Type: Push Group\n"); break;
	case GL_DEBUG_TYPE_POP_GROUP:           fprintf(stderr, "Type: Pop Group\n"); break;
	case GL_DEBUG_TYPE_OTHER:               fprintf(stderr, "Type: Other\n"); break;
	} //std::cout << std::endl;

	switch (severity)
	{
	case GL_DEBUG_SEVERITY_HIGH:         fprintf(stderr, "Severity: high\n"); break;
	case GL_DEBUG_SEVERITY_MEDIUM:       fprintf(stderr, "Severity: medium\n"); break;
	case GL_DEBUG_SEVERITY_LOW:          fprintf(stderr, "Severity: low\n"); break;
	case GL_DEBUG_SEVERITY_NOTIFICATION: fprintf(stderr, "Severity: notification\n"); break;
	} //std::cout << std::endl;
	//std::cout << std::endl;
	fprintf(stderr, "\n");
}


void CEntornVGIView::OnDestroy()
{
	if (m_pDC != NULL && m_hRC != NULL)
	{
		wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);
		m_menu.Allibera();
		m_skinBlanca.Allibera();
		delete ObTaulaBillar;
		ObTaulaBillar = nullptr;
		delete ObTacBillar;
		ObTacBillar = nullptr;
		wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);
	}

	CView::OnDestroy();

	// TODO: Agregue aquí su código de controlador de mensajes
	CDC* pDC = GetDC();
	ReleaseDC(pDC);
}



void CEntornVGIView::OnSize(UINT nType, int cx, int cy)
{
	CView::OnSize(nType, cx, cy);

	// TODO: Agregue aquí su código de controlador de mensajes

	// A resize event occured; cx and cy are the window's new width and height.
	// Find the OpenGL change size function given in the Lab 1 notes and call it here

	// Entorn VGI: MODIFICACIÓ ->Establim les mides de la finestra actual
	w = cx;
	h = cy;
}

void CEntornVGIView::OnInitialUpdate()
{
	CView::OnInitialUpdate();

	CDC* pDC = GetDC();
	//m_glRenderer.PrepareScene(pDC);
	ReleaseDC(pDC);
	// Inicialitzem el billar des del bucle de missatges, no durant WM_PAINT.
	if (m_menuPendentInicialitzar) SetTimer(5001, 50, NULL);
}


/////////////////////////////////////////////////////////////////////////////
// Dibujo de CEntornVGIView

void CEntornVGIView::OnDraw(CDC* /*pDC*/)
{
	CEntornVGIDoc* pDoc = GetDocument();
	ASSERT_VALID(pDoc);
	if (!pDoc)
		return;

	// TODO: agregar aquí el código de dibujo para datos nativos
}


void CEntornVGIView::OnPaint()
{
	CPaintDC dc(this); // device context for painting
	if (m_menuPendentInicialitzar) return;
	// El HUD necessita la mida REAL del client MDI, no una mida anterior.
	CRect areaClient;
	GetClientRect(&areaClient);
	w = areaClient.Width();
	h = areaClient.Height();
	if (w <= 0 || h <= 0) return;
	// TODO: Agregue aquí su código de controlador de mensajes
	// No llama a CView::OnPaint() para mensajes de pintura
	GLdouble vpv[3] = { 0.0, 0.0, 1.0 };

	// Entorn VGI: Activació el contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);

	// Previsualitzacio en viu de la skin (i del seu entorn) mentre es tria al menu
	if (MenuActiu() && m_menu.EnSeleccioSkin())
	{
		const int mostrada = m_menu.SkinMostrada();
		if (m_skinBlanca.SkinActual() != mostrada)
			m_skinBlanca.SeleccionaSkin(mostrada);          // sense DesaPreferencia()
	}
	else if (MenuActiu() && m_skinBlanca.SkinActual() != m_menu.SkinActivaMenu())
	{
		m_skinBlanca.SeleccionaSkin(m_menu.SkinActivaMenu());   // en sortir amb TORNAR
	}

	// EntornVGI: FPS
	beginFrame = clock();	// Iniciar Rellotge per a FPS.

	/*
		// Color de l'objecte condicionat al color de fons
			if ((c_fons.r < 0.5) || (c_fons.g < 0.5) || (c_fons.b < 0.5))
				{	col_obj.r = 1.0;  col_obj.g = 1.0;  col_obj.b = 1.0; col_obj.a = 1.0;
				}
				else {	col_obj.r = 0.0;  col_obj.g = 0.0;  col_obj.b = 0.0; col_obj.a = 1.0;
					 }
	*/

	// Cridem a les funcions de l'escena i la projecció segons s'hagi 
	// seleccionat una projecció o un altra
	switch (projeccio)
	{
	case AXONOM:
		// PROJECCIÓ AXONOMÈTRICA
		// Activació del retall de pantalla
		glEnable(GL_SCISSOR_TEST);

		// Retall
		glScissor(0, 0, w, h);
		glViewport(0, 0, w, h);

		// Aquí farem les crides per a definir Viewport, Projecció i Càmara: INICI -------------------------

		// Aquí farem les cridesper a definir Viewport, Projecció i Càmara:: FI -------------------------
		// Dibuixar Model (escena)
		configura_Escena();     // Aplicar Transformacions Geometriques segons persiana Transformacio i configurar objectes
		dibuixa_Escena();		// Dibuix geometria de l'escena amb comandes GL.

		// Intercanvia l'escena al front de la pantalla
		SwapBuffers(m_pDC->GetSafeHdc());
		break;

	case ORTO:
		// PROJECCIÓ ORTOGRÀFICA
		// Activació del retall de pantalla
		glEnable(GL_SCISSOR_TEST);

		// Retall
		glScissor(0, 0, w, h);
		glViewport(0, 0, w, h);

		// Fons condicionat al color de fons
		if ((c_fons.r < 0.5) || (c_fons.g < 0.5) || (c_fons.b < 0.5))
			FonsB();
		else
			FonsN();

		// Entorn VGI: TO DO -> Aquí farem les quatre crides a ProjeccioOrto i Ortografica per obtenir 
		//						les quatre vistes ortogràfiques. De moment n'activem només una de prova
		//						IMPORTANT: DESCOMENTAR LA RESTA QUAN FUNCIONI LA PRIMERA
		// PLANTA (Inferior Esquerra)
					// Definició de Viewport, Projecció i Càmara
		ProjectionMatrix = Projeccio_Orto();
		ViewMatrix = Vista_Ortografica(shader_programID, 0, OPV.R, c_fons, col_obj, objecte, mida, pas,
			front_faces, oculta, test_vis,
			ilumina, llum_ambient, llumGL, ifixe, ilum2sides,
			eixos, grid, hgrid);
		// Dibuix de l'Objecte o l'Escena
		configura_Escena();     // Aplicar Transformacions Geometriques segons persiana Transformacio i configurar objectes
		dibuixa_Escena();		// Dibuix geometria de l'escena amb comandes GL.
		/*
		// ISOMÈTRICA (Inferior Dreta)
				// Definició de Viewport, Projecció i Càmara
				ProjectionMatrix = Projeccio_Orto();
				ViewMatrix = Vista_Ortografica(shader_programID, 3, OPV.R, c_fons, col_obj, objecte, mida, pas,
							front_faces, oculta, test_vis,
							ilumina, llum_ambient, llumGL, ifixe, ilum2sides,
							eixos, grid, hgrid);
			 // Dibuix de l'Objecte o l'Escena
				configura_Escena();     // Aplicar Transformacions Geometriques segons persiana Transformacio i configurar objectes
				dibuixa_Escena();		// Dibuix geometria de l'escena amb comandes GL.

		// ALÇAT (Superior Esquerra)
				// Definició de Viewport, Projecció i Càmara
				ProjectionMatrix = Projeccio_Orto();
				ViewMatrix = Vista_Ortografica(shader_programID, 1, OPV.R, c_fons, col_obj, objecte, mida, pas,
							front_faces, oculta,
							test_vis, back_line,
							ilumina, llum_ambient, llumGL, ifixe, ilum2sides,
							eixos, grid, hgrid);
				// Dibuix de l'Objecte o l'Escena
				configura_Escena();     // Aplicar Transformacions Geom?triques segons persiana Transformacio i configurar objectes
				dibuixa_Escena();		// Dibuix geometria de l'escena amb comandes GL.

		// PERFIL (Superior Dreta)
				// Definició de Viewport, Projecció i Càmara
				ProjectionMatrix = Projeccio_Orto();
				ViewMatrix = Vista_Ortografica(shader_programID, 2, OPV.R, c_fons, col_obj, objecte, mida, pas,
							front_faces, oculta, test_vis, back_line,
							ilumina, llum_ambient, llumGL, ifixe, ilum2sides,
							eixos, grid, hgrid);
				// Dibuix de l'Objecte o l'Escena
				configura_Escena();     // Aplicar Transformacions Geom?triques segons persiana Transformacio i configurar objectes
				dibuixa_Escena();		// Dibuix geometria de l'escena amb comandes GL.
		*/
		// Intercanvia l'escena al front de la pantalla
		SwapBuffers(m_pDC->GetSafeHdc());
		break;

	case PERSPECT:
		// PROJECCIÓ PERSPECTIVA
				//glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST); // Set Perspective Calculations To Most Accurate
		glDisable(GL_SCISSOR_TEST);		// Desactivació del retall de pantalla

		// Definició de Viewport, Projecció i Càmara
		ProjectionMatrix = Projeccio_Perspectiva(shader_programID, 0, 0, w, h, OPV.R);

		// Definició de la càmera.
		if (camera == CAM_ESFERICA) {
			n[0] = 0;		n[1] = 0;		n[2] = 0;
			ViewMatrix = Vista_Esferica(shader_programID, OPV, Vis_Polar, pan, tr_cpv, tr_cpvF, c_fons, col_obj, objecte, mida, pas,
				front_faces, oculta, test_vis,
				ilumina, llum_ambient, llumGL, ifixe, ilum2sides,
				eixos, grid, hgrid);
		}
		else if (camera == CAM_NAVEGA) {
			if (Vis_Polar == POLARZ) {
				vpv[0] = 0.0;	vpv[1] = 0.0;	vpv[2] = 1.0;
			}
			else if (Vis_Polar == POLARY) {
				vpv[0] = 0.0;	vpv[1] = 1.0;	vpv[2] = 0.0;
			}
			else if (Vis_Polar == POLARX) {
				vpv[0] = 1.0;	vpv[1] = 0.0;	vpv[2] = 0.0;
			}
			ViewMatrix = Vista_Navega(shader_programID, opvN, n, vpv, pan, tr_cpv, tr_cpvF, c_fons, col_obj, objecte, true, pas,
				front_faces, oculta, test_vis,
				ilumina, llum_ambient, llumGL, ifixe, ilum2sides,
				eixos, grid, hgrid);
		}
		else if (camera == CAM_GEODE) {
			ViewMatrix = Vista_Geode(shader_programID, OPV_G, Vis_Polar, pan, tr_cpv, tr_cpvF, c_fons, col_obj, objecte, mida, pas,
				front_faces, oculta, test_vis,
				ilumina, llum_ambient, llumGL, ifixe, ilum2sides,
				eixos, grid, hgrid);
		}

		if (MenuActiu() && !m_pausa && m_menu.PantallaActual() != CMenuBillar::PANT_VICTORIA)
		{
			const float angle = 6.2831853f * static_cast<float>(GetTickCount64() % 105000ULL) / 105000.0f;
			const float aspecte = static_cast<float>(w) / static_cast<float>(h);
			const float separacio = (std::min)(3.0f, (std::max)(0.0f, (aspecte - 1.15f) * 4.0f));
			const glm::vec3 lateral(-std::sin(angle), std::cos(angle), 0.0f);
			const glm::vec3 trasllat = -lateral * separacio;
			const glm::vec3 ull(11.5f * std::cos(angle), 11.5f * std::sin(angle), 5.2f);
			ViewMatrix = glm::lookAt(ull + trasllat, glm::vec3(0.0f, 0.0f, 0.1f) + trasllat, glm::vec3(0.0f, 0.0f, 1.0f));
			glUseProgram(shader_programID);
			glUniformMatrix4fv(glGetUniformLocation(shader_programID, "viewMatrix"), 1, GL_FALSE, &ViewMatrix[0][0]);
		}
		else if (objecte == BILLAR && modeJocActual == MODE_FUTBOL) {
			// VGI_FUTBOL_CAMERA_V58: mateix comportament que el billar, sense interpolacio.
			const bool superior = futbol.camera == 2 || futbol.moviment || futbol.esperaGol > 0.0f;
			if (superior) {
				const float altura = (std::max)(11.8f, 10.8f * (float)h / (float)(std::max)(w, 1));
				ViewMatrix = glm::lookAt(glm::vec3(0, 0, altura), glm::vec3(0, 0, 0), glm::vec3(0, 1, 0));
			}
			else {
				const auto p = futbol.p[futbol.seleccio];
				float pos[3] = { p.x, p.y, 0.32f };
				float centre[3] = { 0.0f, 0.0f, 0.1f };
				// Reutilitzem la mateixa funcio de camera de tir del billar classic.
				ViewMatrix = configuracioCamera(CAM_TIR, pos, glm::degrees(futbol.angle),
					m_distanciaTir, m_distanciaPerSobre, centre);
			}
			glUseProgram(shader_programID);
			glUniformMatrix4fv(glGetUniformLocation(shader_programID, "viewMatrix"), 1, GL_FALSE, &ViewMatrix[0][0]);
		}
		else if (objecte == BILLAR && passeigEscacs && !MenuActiu()) {
			glm::vec3 d(std::cos(anglePasseig) * std::cos(pitchPasseig), std::sin(anglePasseig) * std::cos(pitchPasseig), std::sin(pitchPasseig));
			ViewMatrix = glm::lookAt(ullEscacs, ullEscacs + d, glm::vec3(0, 0, 1));
			glUseProgram(shader_programID);
			glUniformMatrix4fv(glGetUniformLocation(shader_programID, "viewMatrix"), 1, GL_FALSE, &ViewMatrix[0][0]);
		}
		else if (objecte == BILLAR && !modeCameraBillar)
		{
			float posicioBlanca[3] = { posicioBolaBlancaX, posicioBolaBlancaY, 0.25f };
			float centreTaula[3] = { 0.0f, 0.0f, 0.1f };
			const float altura = (std::max)(11.8f, 10.8f * (float)h / (float)(std::max)(w, 1));
			// VGI_ESCACS_ZENITAL_V514: fixa, vertical i amb enquadrament adaptatiu.
			if (modeJocActual == MODE_ESCACS && m_cameraAct == CAM_SUPERIOR) {
				const float aspecte = (float)(std::max)(w, 1) / (float)(std::max)(h, 1);
				const float dist = (std::max)(6.4f, 10.6f / aspecte + 0.45f);
				ViewMatrix = configuracioCamera(CAM_SUPERIOR, posicioBlanca,
					glm::degrees(angleTac), m_distanciaTir, dist, centreTaula);
			}
			else {
				ViewMatrix = configuracioCamera(m_cameraAct,
					posicioBlanca, glm::degrees(angleTac),
					m_distanciaTir, altura, centreTaula);
			}
			glUseProgram(shader_programID);
			glUniformMatrix4fv(glGetUniformLocation(shader_programID, "viewMatrix"),
				1, GL_FALSE, &ViewMatrix[0][0]);
		}

		// Dibuix de l'Objecte o l'Escena
		configura_Escena();     // Aplicar Transformacions Geometriques segons persiana Transformacio i configurar objectes.
		dibuixa_Escena();		// Dibuix geometria de l'escena amb comandes GL.

		if (MenuActiu())
			m_menu.Dibuixa(w, h);
		else if (objecte == BILLAR)
		{
			CMenuBillar::HUDInfo hud;
			hud.escacs = modeJocActual == MODE_ESCACS;
			hud.punts1 = partidaDosJugadors.puntsEscacs(1); hud.punts2 = partidaDosJugadors.puntsEscacs(2); hud.exploracio = passeigEscacs;
			hud.jugador = partidaDosJugadors.jugadorActual();
			hud.grup1 = partidaDosJugadors.grupJugador(1);
			hud.grup2 = partidaDosJugadors.grupJugador(2);
			hud.restants1 = partidaDosJugadors.bolesRestants(1);
			hud.restants2 = partidaDosJugadors.bolesRestants(2);
			hud.tirsDisponibles = partidaDosJugadors.tirsDisponibles();
			hud.missatge = m_tempsAvisPartida > 0.0f ? m_avisPartida : L"";
			hud.missatgeFalta = m_avisEsFalta;
			hud.tempsAvisEscacs = m_tempsAvisPartida;
			for (int i = 1; i <= 15; ++i)
				hud.embocades[i] = !bolesColorActives[i - 1];
			hud.segons = (int)m_segonsPartida;
			hud.forca = (std::min)(1.0f, velocitatTacPunta / 3.5f);
			hud.superior = m_cameraAct == CAM_SUPERIOR;
			hud.blancaEnMa = partidaDosJugadors.blancaEnMa();
			if (modeJocActual == MODE_FUTBOL) {
				hud.futbol = true; hud.punts1 = futbol.gols[0]; hud.punts2 = futbol.gols[1];
				hud.equipFutbol[0] = futbol.equipacio[0]; hud.equipFutbol[1] = futbol.equipacio[1];
				hud.superior = futbol.camera == 2 || futbol.moviment || futbol.esperaGol > 0.0f; // V58
				hud.jugadorFutbol = futbol.torn; hud.seleccioFutbol = futbol.seleccio - (futbol.torn == 1 ? 0 : 5);
				hud.forca = futbol.forca; hud.golFutbol = futbol.esperaGol > 0 ? futbol.ultimGol : 0; hud.tempsGolFutbol = futbol.esperaGol;
			}
			m_menu.Dibuixa(w, h, &hud);
		}

		// Intercanvia l'escena al front de la pantalla
		SwapBuffers(m_pDC->GetSafeHdc());
		break;

	default:
		// Càrrega SHADERS
		// Càrrega Shader Eixos
		if (!eixos_programID) eixos_programID = shaderEixos.loadFileShaders(".\\shaders\\eixos.VERT", ".\\shaders\\eixos.FRAG");

		// Càrrega Shader de Gouraud
		if (!shader_programID) {
			shader_programID = shaderLighting.loadFileShaders(".\\shaders\\gouraud_shdrML.vert", ".\\shaders\\gouraud_shdrML.frag");
			shader = GOURAUD_SHADER;
		}

		// Entorn VGI: Creació de la llista que dibuixarà els eixos Coordenades Món. Funció on està codi per dibuixar eixos	
		if (!eixos_Id) eixos_Id = deixos();						// Funció que defineix els Eixos Coordenades Món com un VAO.

		// Crida a la funció Fons Blanc
		FonsB();

		// Intercanvia l'escena al front de la pantalla
		SwapBuffers(m_pDC->GetSafeHdc());
		break;
	}

	// EntornVGI: FPS
	endFrame = clock();
	deltaTime += endFrame - beginFrame;
	frames++;

	if ((deltaTime / (double)CLOCKS_PER_SEC) * 1000.0 > 1000.0)
	{ //every second
		frameRate = (double)frames * 0.5 + frameRate * 0.5; //more stable
		frames = 0;
		deltaTime -= CLOCKS_PER_SEC;
		averageFrameTimeMilliseconds = 1000.0 / (frameRate == 0 ? 0.001 : frameRate);
		fps = (frameRate == 0 ? 0.001 : frameRate);
	}

	// Entorn VGI: Desactivació el contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	//  Actualitzar la barra d'estat de l'aplicació amb els valors R,A,B,PVx,PVy,PVz
	Barra_Estat();

}

// configura_Escena: Funcio que configura els parametres de Model i dibuixa les
//                   primitives OpenGL dins classe Model
void CEntornVGIView::configura_Escena()
{
	// Aplicar Transformacions Geometriques segons persiana Transformacio i Quaternions
	GTMatrix = instancia(transf, TG, TGF);
}

// dibuixa_Escena: Funcio que crida al dibuix dels diferents elements de l'escana
void CEntornVGIView::dibuixa_Escena()
{
	//	Dibuix SkyBox Cúbic.
	if (SkyBoxCube) dibuixa_Skybox(skC_programID, cubemapTexture, Vis_Polar, ProjectionMatrix, ViewMatrix);

	//	Dibuix Coordenades Món i Reixes.
	dibuixa_Eixos(eixos_programID, eixos, eixos_Id, grid, hgrid, ProjectionMatrix, ViewMatrix);

	// Escalat d'objectes, per adequar-los a les vistes ortogràfiques (Pràctica 2)
	//	GTMatrix = glm::scale();

	//	Dibuix geometria de l'escena amb comandes GL.
	// El tac recula segons la potencia triada, arriba a la blanca quan
	// s'aplica l'impuls i despres es retira per no travessar-la visualment.
	float desplacamentTac = 0.0f;
	if (carregantTir || m_carregantEspai)
		desplacamentTac = 0.04f + velocitatTacPunta * 0.30f;
	else if (animantTir)
	{
		const float recorregutReculada = 0.04f + velocitatTacPunta * 0.30f;
		if (tempsAnimacioTac < 0.15f)
			desplacamentTac = recorregutReculada * (1.0f - tempsAnimacioTac / 0.15f);
		else
		{
			const float progrRetirada = (std::min)(1.0f, (tempsAnimacioTac - 0.15f) / 0.17f);
			desplacamentTac = 0.08f * (std::max)(0.0f, progrRetirada);
		}
	}
	glm::vec2 posicionsVisuals[15];
	bool bolesVisuals[15];
	float enfonsamentTronera[16] = {};
	for (int i = 0; i < 15; ++i)
	{
		posicionsVisuals[i] = posicioBolesColor[i];
		bolesVisuals[i] = bolesColorActives[i];
	}
	float blancaVisualX = posicioBolaBlancaX;
	float blancaVisualY = posicioBolaBlancaY;
	bool blancaVisualActiva = bolaBlancaActiva;
	for (int i = 0; i < 16; ++i)
	{
		if (m_tempsForat[i] <= 0.0f) continue;
		const float progr = 1.0f - m_tempsForat[i] / 0.42f;
		enfonsamentTronera[i] = (std::min)(1.0f, (std::max)(0.0f, progr));
		const glm::vec2 pos = glm::mix(m_entradaForat[i], m_centreForat[i], enfonsamentTronera[i] * 0.75f);
		if (i == 0)
		{
			blancaVisualX = pos.x;
			blancaVisualY = pos.y;
			blancaVisualActiva = true;
		}
		else
		{
			posicionsVisuals[i - 1] = pos;
			bolesVisuals[i - 1] = true;
		}
	}

	// Dues trajectories independents: la blanca segueix la seva direccio real
		// fins al primer contacte o banda; la bola objectiu surt des del seu centre.
	PrediccioTirBillar prediccioTir;
	if (objecte == BILLAR && modeJocActual == MODE_CLASSIC && !MenuActiu() &&
		!partidaDosJugadors.tirEnCurs() && partidaDosJugadors.guanyador() == 0)
		prediccioTir.troneraNegra = partidaDosJugadors.troneraFinalNegra(partidaDosJugadors.jugadorActual());
	const bool potPredirTir = objecte == BILLAR &&
		(modeJocActual == MODE_CLASSIC || modeJocActual == MODE_ESCACS) &&
		!MenuActiu() && bolaBlancaActiva && BolesAturadesBillar() &&
		!animantTir && !carregantTir && !m_carregantEspai &&
		(modeJocActual == MODE_ESCACS || !partidaDosJugadors.blancaEnMa());
	if (potPredirTir)
	{
		const float radiBola = 0.11f;
		const float radiCombinat = 2.0f * radiBola;
		const float infinit = (std::numeric_limits<float>::max)();
		const glm::vec2 blanca(blancaVisualX, blancaVisualY);
		const glm::vec2 direccio(std::cos(angleTac), std::sin(angleTac));
		const float limitX = (ObTaulaBillar != nullptr ? 4.312f : 4.84f) - radiBola;
		const float limitY = (ObTaulaBillar != nullptr ? 2.156f : 2.34f) - radiBola;
		// La guia visual arriba fins a la cara interior de la banda. La prediccio
		// de col.lisio continua utilitzant els limits del centre de la bola.
		const float limitXVisual = (ObTaulaBillar != nullptr ? 4.312f : 4.84f);
		const float limitYVisual = (ObTaulaBillar != nullptr ? 2.156f : 2.34f);

		// Distancia fins al primer xoc amb una banda (centre de la bola).
		auto distanciaFinsBanda = [&](const glm::vec2& origen, const glm::vec2& dir) -> float
			{
				float tx = infinit;
				float ty = infinit;
				if (dir.x > 0.000001f) tx = (limitX - origen.x) / dir.x;
				else if (dir.x < -0.000001f) tx = (-limitX - origen.x) / dir.x;
				if (dir.y > 0.000001f) ty = (limitY - origen.y) / dir.y;
				else if (dir.y < -0.000001f) ty = (-limitY - origen.y) / dir.y;
				return (std::max)(0.0f, (std::min)(tx, ty));
			};

		// Extrem de la guia dibuixada: arriba a la paret, no s'atura un radi
		// abans com ha de fer fisicament el centre de la bola en tocar la banda.
		auto distanciaFinsParetVisual = [&](const glm::vec2& origen, const glm::vec2& dir) -> float
			{
				float tx = infinit;
				float ty = infinit;
				if (dir.x > 0.000001f) tx = (limitXVisual - origen.x) / dir.x;
				else if (dir.x < -0.000001f) tx = (-limitXVisual - origen.x) / dir.x;
				if (dir.y > 0.000001f) ty = (limitYVisual - origen.y) / dir.y;
				else if (dir.y < -0.000001f) ty = (-limitYVisual - origen.y) / dir.y;
				return (std::max)(0.0f, (std::min)(tx, ty));
			};

		// Primer contacte entre la trajectoria del centre i una altra bola.
		auto distanciaFinsBola = [&](const glm::vec2& origen, const glm::vec2& dir,
			const glm::vec2& centre, float radi) -> float
			{
				const glm::vec2 relatiu = centre - origen;
				const float projeccio = glm::dot(relatiu, dir);
				if (projeccio <= 0.0f) return infinit;
				const float distanciaCentre2 = glm::dot(relatiu, relatiu);
				const float distanciaPerpendicular2 = distanciaCentre2 - projeccio * projeccio;
				const float radi2 = radi * radi;
				if (distanciaPerpendicular2 > radi2) return infinit;
				const float arrel = std::sqrt((std::max)(0.0f, radi2 - distanciaPerpendicular2));
				const float distancia = projeccio - arrel;
				return distancia >= 0.0f ? distancia : infinit;
			};

		// Primer obstacle: la banda es el limit inicial i qualsevol bola anterior
		// la substitueix. El radi combinat correspon al contacte entre dues boles.
		float distanciaPrimerXoc = distanciaFinsBanda(blanca, direccio);
		int indexObjectiu = -1;
		for (int i = 0; i < 15; ++i)
		{
			if (!bolesVisuals[i] || m_tempsForat[i + 1] > 0.0f) continue;
			const float distancia = distanciaFinsBola(blanca, direccio, posicionsVisuals[i], radiCombinat);
			if (distancia < distanciaPrimerXoc)
			{
				distanciaPrimerXoc = distancia;
				indexObjectiu = i;
			}
		}

		prediccioTir.activa = true;
		prediccioTir.iniciAproximacio = blanca;
		// Si no hi ha cap bola abans de la banda, allarguem nomes la guia visual
		// fins a la paret. Si hi ha una bola, conservem el punt exacte de contacte.
		const float distanciaFinalAproximacio = indexObjectiu >= 0
			? distanciaPrimerXoc
			: distanciaFinsParetVisual(blanca, direccio);
		prediccioTir.finalAproximacio = blanca + direccio * distanciaFinalAproximacio;

		if (indexObjectiu >= 0)
		{
			const int numeroBola = indexObjectiu + 1;
			const int jugador = partidaDosJugadors.jugadorActual();
			const int grupJugador = partidaDosJugadors.grupJugador(jugador);
			const int bolesRestants = partidaDosJugadors.bolesRestants(jugador);
			bool contacteCorrecte = false;
			if (modeJocActual == MODE_ESCACS)
			{
				// En Chess Billar el primer contacte valid ha de ser una peca rival.
				// Les peces 1..7 pertanyen al jugador 1 i les 9..15 al jugador 2.
				const int grupObjectiu = numeroBola >= 1 && numeroBola <= 7 ? 1 :
					(numeroBola >= 9 && numeroBola <= 15 ? 2 : 0);
				contacteCorrecte = grupObjectiu != 0 && grupObjectiu == 3 - jugador;
			}
			else if (numeroBola == 8)
				contacteCorrecte = grupJugador != 0 && bolesRestants == 0;
			else if (grupJugador == 0)
				contacteCorrecte = true;
			else if (bolesRestants > 0)
				contacteCorrecte = ReglesDosJugadors::grupDeBola(numeroBola) == grupJugador;
			else
				contacteCorrecte = numeroBola == 8;

			// Bola fantasma: el centre de la blanca quan les dues superficies es toquen.
			// La linia d aproximacio arriba a aquest centre; el cercle te radi radiBola
			// i queda tangent a la superficie de la bola objectiu.
			const glm::vec2 centreObjectiu = posicionsVisuals[indexObjectiu];
			const glm::vec2 centreBlancaEnContacte = blanca + direccio * distanciaPrimerXoc;
			prediccioTir.centreFantasma = centreBlancaEnContacte;
			prediccioTir.finalAproximacio = centreBlancaEnContacte;
			prediccioTir.hiHaContacte = true;
			prediccioTir.contacteCorrecte = contacteCorrecte;
			const glm::vec2 separacioContacte = centreObjectiu - centreBlancaEnContacte;
			const float longitudSeparacio = glm::length(separacioContacte);
			const glm::vec2 direccioSortida = longitudSeparacio > 0.0001f
				? separacioContacte / longitudSeparacio : direccio;

			// Desviacio ideal de la blanca sense efectes: queda la component
			// tangencial de la velocitat incident (model de boles iguals).
			const glm::vec2 componentTangencial = direccio -
				direccioSortida * glm::dot(direccio, direccioSortida);
			const float longitudTangencial = glm::length(componentTangencial);
			if (longitudTangencial > 0.025f)
			{
				const glm::vec2 direccioDesviacio = componentTangencial / longitudTangencial;
				float distanciaDesviacio = distanciaFinsBanda(centreBlancaEnContacte, direccioDesviacio);
				for (int i = 0; i < 15; ++i)
				{
					if (i == indexObjectiu || !bolesVisuals[i] || m_tempsForat[i + 1] > 0.0f) continue;
					const float distancia = distanciaFinsBola(centreBlancaEnContacte, direccioDesviacio,
						posicionsVisuals[i], radiCombinat);
					if (distancia < distanciaDesviacio) distanciaDesviacio = distancia;
				}
				const float llargadaDesviacio = 0.55f;
				const float distanciaFinalDesviacio = (std::min)(distanciaDesviacio, radiBola + llargadaDesviacio);
				if (distanciaFinalDesviacio > radiBola + 0.015f)
				{
					prediccioTir.hiHaDesviacioBlanca = true;
					prediccioTir.iniciDesviacioBlanca = centreBlancaEnContacte + direccioDesviacio * radiBola;
					prediccioTir.finalDesviacioBlanca = centreBlancaEnContacte + direccioDesviacio * distanciaFinalDesviacio;
				}
			}

			// En Chess Billar la prediccio de col.lisio es mostra per a qualsevol peca,
			// encara que el contacte sigui una falta: la peca tambe es mou fisicament.
			// En el billar classic es conserva el criteri original de contacte correcte.
			if (contacteCorrecte || modeJocActual == MODE_ESCACS)
			{
				prediccioTir.iniciSortida = centreObjectiu;
				// La sortida es calcula des del centre de la bola colpejada.
				float distanciaSortida = distanciaFinsBanda(centreObjectiu, direccioSortida);
				for (int i = 0; i < 15; ++i)
				{
					if (i == indexObjectiu || !bolesVisuals[i] || m_tempsForat[i + 1] > 0.0f)
						continue;
					const float distancia = distanciaFinsBola(centreObjectiu, direccioSortida,
						posicionsVisuals[i], radiCombinat);
					if (distancia < distanciaSortida)
					{
						distanciaSortida = distancia;
					}
				}

				// La sortida depen de l'angle de tall: a 0 graus te la llargada
				// maxima (3.30). A mesura que augmenta l'angle, s'escurca de forma
				// molt mes marcada; a 90 graus la longitud teorica es zero.
				const float alineacio = (std::max)(0.0f, (std::min)(1.0f,
					glm::dot(direccio, direccioSortida)));
				const float alineacio2 = alineacio * alineacio;
				const float llargadaSegonsAngle = 0.8f * alineacio2 * alineacio2;

				// Es conserva el tall pel primer obstacle, encara que sigui abans
				// de la llargada que correspondria a l'angle. L'origen es el centre.
				distanciaSortida = (std::min)(distanciaSortida, llargadaSegonsAngle);
				prediccioTir.finalSortida = prediccioTir.iniciSortida + direccioSortida * distanciaSortida;
			}
		}
	}
	dibuixa_EscenaGL(shader_programID, eixos, eixos_Id, grid, hgrid, objecte, col_obj, sw_material,
		textura, texturesID, textura_map, tFlag_invert_Y,
		npts_T, PC_t, pas_CS, sw_Punts_Control, dibuixa_TriedreFrenet,
		ObOBJ,				// Classe de l'objecte OBJ que conté els VAO's
		GTMatrix, texturesBoles,
		blancaVisualX, blancaVisualY, rotacioBolaBlanca, blancaVisualActiva,
		posicionsVisuals, rotacioBolesColor, bolesVisuals,
		angleTac, desplacamentTac,
		(!MenuActiu() || m_pausa) && bolaBlancaActiva && (BolesAturadesBillar() || animantTir),
		enfonsamentTronera,
		!MenuActiu() && partidaDosJugadors.blancaEnMa(), ObTaulaBillar, modeJocActual == MODE_ESCACS, modeJocActual == MODE_FUTBOL ? &futbol : nullptr, m_futbolFitxaSeleccionada,
		&prediccioTir, &m_skinBlanca, m_maEscacs, partidaDosJugadors.jugadorActual(),
		modeJocActual == MODE_ESCACS && m_cameraAct == CAM_SUPERIOR && !passeigEscacs && !modeCameraBillar, ObTacBillar);
}


// Barra_Estat: Actualitza la barra d'estat (Status Bar) de l'aplicació amb els
//      valors R,A,B,PVx,PVy,PVz en Visualització Interactiva.
void CEntornVGIView::Barra_Estat()
{
	CString sss;
	CEsfe3D OPVAux = { 0.0,0.0,0.0 };
	double PVx, PVy, PVz;
	//GLdouble color;

// Status Bar fitxer fractal
	if (nom != "") GetStatusBar().SetPaneText(0, nom);

	// Càlcul dels valors per l'opció Vista->Navega
	if (projeccio != CAP && projeccio != ORTO) {
		if (camera == CAM_ESFERICA)
		{	// Càmera Esfèrica
			OPVAux.R = OPV.R; OPVAux.alfa = OPV.alfa; OPVAux.beta = OPV.beta;
		}
		else if (camera == CAM_NAVEGA)
		{	// Càmera Navega
			OPVAux.R = sqrt(opvN.x * opvN.x + opvN.y * opvN.y + opvN.z * opvN.z);
			OPVAux.alfa = (asin(opvN.z / OPVAux.R) * 180) / PI;
			OPVAux.beta = (atan(opvN.y / opvN.x)) * 180 / PI;
		}
		else {	// Càmera Geode
			OPVAux.R = OPV_G.R; OPVAux.alfa = OPV_G.alfa; OPVAux.beta = OPV_G.beta;
		}
	}
	else {
		OPVAux.R = OPV.R; OPVAux.alfa = OPV.alfa; OPVAux.beta = OPV.beta;
	}

	// Status Bar R Origen Punt de Vista
	if (projeccio == CAP) buffer = "       ";
	else if (projeccio == ORTO) buffer = " ORTO   ";
	else if (camera == CAM_NAVEGA) buffer = " NAV   ";
	else buffer.Format(_T("%.1f"), OPVAux.R);
	sss = _T("R=") + buffer;
	// Refrescar posició R Status Bar
	GetStatusBar().SetPaneText(1, sss);

	// Status Bar angle alfa Origen Punt de Vista
	if (projeccio == CAP) buffer = "       ";
	else if (projeccio == ORTO) buffer = "ORTO   ";
	else if (camera == CAM_NAVEGA) buffer = " NAV   ";
	else buffer.Format(_T("%.1f"), OPVAux.alfa);
	sss = _T("alf=") + buffer;
	// Refrescar posició angleh Status Bar
	GetStatusBar().SetPaneText(2, sss);

	// Status Bar angle beta Origen Punt de Vista
	if (projeccio == CAP) buffer = "       ";
	else if (projeccio == ORTO) buffer = "ORTO   ";
	else if (camera == CAM_NAVEGA) buffer = " NAV   ";
	else buffer.Format(_T("%.1f"), OPVAux.beta);
	sss = _T("bet=") + buffer;
	// Refrescar posició anglev Status Bar
	GetStatusBar().SetPaneText(3, sss);

	// Transformació PV de Coord. esfèriques (R,anglev,angleh) --> Coord. cartesianes (PVx,PVy,PVz)
	if (camera == CAM_NAVEGA) { PVx = opvN.x; PVy = opvN.y; PVz = opvN.z; }
	else {
		if (Vis_Polar == POLARZ) {
			PVx = OPVAux.R * cos(OPVAux.beta * PI / 180) * cos(OPVAux.alfa * PI / 180);
			PVy = OPVAux.R * sin(OPVAux.beta * PI / 180) * cos(OPVAux.alfa * PI / 180);
			PVz = OPVAux.R * sin(OPVAux.alfa * PI / 180);
			if (camera == CAM_GEODE)
			{	// Vector camp on mira (cap a (R,alfa,beta)
				PVx = PVx + cos(OPVAux.beta * PI / 180) * cos(OPVAux.alfa * PI / 180);
				PVy = PVy + sin(OPVAux.beta * PI / 180) * cos(OPVAux.alfa * PI / 180);
				PVz = PVz + sin(OPVAux.alfa * PI / 180);
			}
		}
		else if (Vis_Polar == POLARY) {
			PVx = OPVAux.R * sin(OPVAux.beta * PI / 180) * cos(OPVAux.alfa * PI / 180);
			PVy = OPVAux.R * sin(OPVAux.alfa * PI / 180);
			PVz = OPVAux.R * cos(OPVAux.beta * PI / 180) * cos(OPVAux.alfa * PI / 180);
			if (camera == CAM_GEODE)
			{	// Vector camp on mira (cap a (R,alfa,beta)
				PVx = PVx + sin(OPVAux.beta * PI / 180) * cos(OPVAux.alfa * PI / 180);
				PVy = PVy + sin(OPVAux.alfa * PI / 180);
				PVz = PVz + cos(OPVAux.beta * PI / 180) * cos(OPVAux.alfa * PI / 180);
			}
		}
		else {
			PVx = OPVAux.R * sin(OPVAux.alfa * PI / 180);
			PVy = OPVAux.R * cos(OPVAux.beta * PI / 180) * cos(OPVAux.alfa * PI / 180);
			PVz = OPVAux.R * sin(OPVAux.beta * PI / 180) * cos(OPVAux.alfa * PI / 180);
			if (camera == CAM_GEODE)
			{	// Vector camp on mira (cap a (R,alfa,beta)
				PVx = PVx + sin(OPVAux.alfa * PI / 180);
				PVy = PVy + cos(OPVAux.beta * PI / 180) * cos(OPVAux.alfa * PI / 180);
				PVz = PVz + sin(OPVAux.beta * PI / 180) * cos(OPVAux.alfa * PI / 180);
			}
		}
	}

	// Status Bar PVx
	if (projeccio == CAP) buffer = "       ";
	else if (pan) double2CString(tr_cpv.x);
	else double2CString(PVx);
	sss = _T("PVx=") + buffer;
	// Refrescar posició PVx Status Bar
	GetStatusBar().SetPaneText(4, sss);

	// Status Bar PVy
	if (projeccio == CAP) buffer = "       ";
	else if (pan) double2CString(tr_cpv.y);
	else double2CString(PVy);
	sss = _T("PVy=") + buffer;
	// Refrescar posició PVy Status Bar
	GetStatusBar().SetPaneText(5, sss);

	// Status Bar PVz
	if (projeccio == CAP) buffer = "       ";
	else if (pan) double2CString(tr_cpv.z);
	else double2CString(PVz);
	sss = _T("PVz=") + buffer;
	// Refrescar posició PVz Status Bar
	GetStatusBar().SetPaneText(6, sss);

	// Status Bar per indicar el modus de canvi de color (FONS o OBJECTE)
	sss = " ";
	if (sw_grid) sss = "GRID";
	else if (pan) sss = " PAN";
	else if (camera == CAM_NAVEGA) sss = " NAV";
	else if (sw_color) sss = " OBJ";
	else sss = "FONS";

	// Refrescar posició Transformacions en Status Bar
	GetStatusBar().SetPaneText(7, sss);

	// Status Bar per indicar tipus de Transformació (TRAS, ROT, ESC)
	sss = " ";
	if (transf) {
		if (rota) sss = "ROT";
		else if (trasl) sss = "TRA";
		else if (escal) sss = "ESC";
	}
	else if ((!sw_grid) && (!pan) && (camera != CAM_NAVEGA))
	{	// Components d'intensitat de fons que varien per teclat
		if ((fonsR) && (fonsG) && (fonsB)) sss = " RGB";
		else if ((fonsR) && (fonsG)) sss = " RG ";
		else if ((fonsR) && (fonsB)) sss = " R   B";
		else if ((fonsG) && (fonsB)) sss = "   GB";
		else if (fonsR) sss = " R  ";
		else if (fonsG) sss = "   G ";
		else if (fonsB) sss = "      B";
	}
	// Refrescar posició Transformacions en Status Bar
	GetStatusBar().SetPaneText(8, sss);

	/*
	// Entorn VGI. ROBOT: Visualització angles Robot
		if ((objecte == ROBOT) && (sw_robot))
		{
			if (sh_rmov) {
				buffer.Format(_T("%.1f"), angles_R[0]);
				sss = _T("  ") + buffer + _T("   ");

				buffer.Format(_T("%.1f"), angles_R[1]);
				sss = sss + buffer + _T("   ");

				buffer.Format(_T("%.1f"), angles_R[5]);
				sss = sss + buffer;
			}
			else {
				buffer.Format(_T("%.1f"), angles_R[2]);
				sss = _T("  ") + buffer + _T("   ");

				buffer.Format(_T("%.1f"), angles_R[3]);
				sss = sss + buffer + _T("   ");

				buffer.Format(_T("%.1f"), angles_R[4]);
				sss = sss + buffer;
			}
		}
		else
	*/

	// Status Bar dels paràmetres de Transformació, Color i posicions de Robot i Cama
	if (transf)
	{
		sss = " ";
		if (rota)
		{
			buffer.Format(_T("%.1f"), TG.VRota.x);
			sss = _T("  ") + buffer + _T("   ");

			buffer.Format(_T("%.1f"), TG.VRota.y);
			sss = sss + buffer + _T("   ");

			buffer.Format(_T("%.1f"), TG.VRota.z);
			sss = sss + buffer;
		}
		else if (trasl)
		{
			buffer.Format(_T("%.1f"), TG.VTras.x);
			sss = _T("  ") + buffer + _T("   ");

			buffer.Format(_T("%.1f"), TG.VTras.y);
			sss = sss + buffer + _T("   ");

			buffer.Format(_T("%.1f"), TG.VTras.z);
			sss = sss + buffer;
		}
		else if (escal)
		{
			buffer.Format(_T("%.2f"), TG.VScal.x);
			sss = _T(" ") + buffer + _T("  ");

			buffer.Format(_T("%.2f"), TG.VScal.y);
			sss = sss + buffer + _T("  ");

			buffer.Format(_T("%.2f"), TG.VScal.x);
			sss = sss + buffer;
		}
	}
	else if ((!sw_grid) && (!pan) && (camera != CAM_NAVEGA))
	{	// Color fons
		sss = " ";
		if (!sw_color)
		{
			buffer.Format(_T("%.3f"), c_fons.r);
			sss = _T(" ") + buffer + _T("  ");

			buffer.Format(_T("%.3f"), c_fons.g);
			sss = sss + buffer + _T("  ");

			buffer.Format(_T("%.3f"), c_fons.b);
			sss = sss + buffer;
		}
		else
		{	// Color objecte
			buffer.Format(_T("%.3f"), col_obj.r);
			sss = _T(" ") + buffer + _T("  ");

			buffer.Format(_T("%.3f"), col_obj.g);
			sss = sss + buffer + _T("  ");

			buffer.Format(_T("%.3f"), col_obj.b);
			sss = sss + buffer;
		}
	}

	// Refrescar posició dels paràmetres de Transformació, Color i posicions de Robot i Cama
	GetStatusBar().SetPaneText(9, sss);

	// Status Bar per indicar el pas del Fractal
	if (objecte == O_FRACTAL)
	{
		buffer.Format(_T("%.1d"), pas);
		sss = _T("Pas=") + buffer;
	}
	/*
		// Entorn VGI. ROBOT: Status Bar pels Keyframes del moviment del robot
		else if ((objecte == ROBOT) && (sw_robot))
		{
			if (np_In == 1) sss = " KEYFR 0";
			else if (np_In == 2) sss = " KEYFR 1";
			else if (np_In == 3) sss = " KEYFR 2";
			else if (np_In == 4) sss = " KEYFR 3";
			else if (np_In == 5) sss = " KEYFR 4";
			else sss = "       ";
		}
	*/
	else { sss = "          "; }

	// Refrescar Pas de dibuix del fractal en Status Bar
	GetStatusBar().SetPaneText(10, sss);

	//buffer.Format(_T("%.2f"), averageFrameTimeMilliseconds);	// Milisegons per a cada frama
	//sss = _T("t=") + buffer;
	buffer.Format(_T("%.2f"), fps);	// Nombre de frames per segon (FPS)
	sss = _T("fps=") + buffer;

	// Refrescar FPS en Status Bar
	GetStatusBar().SetPaneText(11, sss);
}

void CEntornVGIView::double2CString(double varf)
{
	double vdouble;
	vdouble = varf;
	if (abs(varf) < 1.0) buffer.Format(_T("%.5f"), varf);
	else if (abs(varf) < 99.0) buffer.Format(_T("%.4f"), varf);
	else if (abs(varf) < 999.0) buffer.Format(_T("%.3f"), varf);
	else if (abs(varf) < 9999.0) buffer.Format(_T("%.2f"), varf);
	else if (abs(varf) < 99999.0) buffer.Format(_T("%.1f"), varf);
	else buffer.Format(_T("%.0f"), varf);

}


/* ------------------------------------------------------------------------- */
/*                           CONTROL DEL TECLAT                              */
/* ------------------------------------------------------------------------- */

// OnKeyDown: Funció de tractament de teclat (funció que es crida quan es prem una tecla)
//   PARÀMETRES:
//    - nChar: Codi del caracter seleccionat
//    - nRepCnt: Nombre de vegades que s'ha apretat la tecla (acceleració)
//    - nFlags: Flags d'interrupció activats.
BOOL CEntornVGIView::OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message)
{
	if (objecte == BILLAR && nHitTest == HTCLIENT)
	{
		CPoint pt; ::GetCursorPos(&pt); ScreenToClient(&pt);
		// El cursor reapareix al menu, sobre PAUSA i per recol.locar la blanca.
		const bool visible = MenuActiu() || m_menu.BotoPausa(pt.x, pt.y, w, h) ||
			partidaDosJugadors.blancaEnMa() || modeJocActual == MODE_FUTBOL;
		::SetCursor(visible ? ::LoadCursor(NULL, IDC_ARROW) : NULL);
		return TRUE;
	}
	return CView::OnSetCursor(pWnd, nHitTest, message);
}

void CEntornVGIView::ActualitzaEspaiClassic(bool premut)
{
	if (!premut)
	{
		espaiClassicBloquejat = false;
		if (m_carregantEspai)
		{
			m_carregantEspai = false;
			ComencaTirBillar();
		}
		return;
	}
	if (espaiClassicBloquejat) return;
	espaiClassicBloquejat = true;
	if (!m_carregantEspai && !carregantTir && !animantTir && bolaBlancaActiva &&
		!m_arrossegantBlanca && BolesAturadesBillar() && partidaDosJugadors.potTirar() &&
		(!partidaDosJugadors.blancaEnMa() || PotMoureBlanca(posicioBolaBlancaX, posicioBolaBlancaY)))
	{
		if (modeCameraBillar) OnCameraTir();
		m_carregantEspai = true;
		m_tempsCarregaEspai = 0.0f;
		velocitatTacPunta = 0.55f;
		InvalidateRect(NULL, false);
	}
}

void CEntornVGIView::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
	// VGI: open the guide for the current mode without restarting the match.
	if (objecte == BILLAR && !MenuActiu() && nChar == 'H')
	{
		if (nFlags & 0x4000) return;
		m_enMenu = true;
		m_pausa = true;
		carregantTir = false;
		m_arrossegantBlanca = false;
		m_carregantEspai = false;
		espaiClassicBloquejat = true;
		if (::GetCapture() == m_hWnd) ReleaseCapture();
		if (modeJocActual == MODE_FUTBOL) futbol.pausa();
		m_menu.ModeEscacs(modeJocActual == MODE_ESCACS);
		m_menu.ModeFutbol(modeJocActual == MODE_FUTBOL);
		m_menu.MostraGuiaPartida();
		SetFocus();
		::SetCursor(::LoadCursor(NULL, IDC_ARROW));
		InvalidateRect(NULL, false);
		return;
	}
	if (objecte == BILLAR && modeJocActual == MODE_FUTBOL && !MenuActiu()) {
		if (nChar == VK_ESCAPE) { futbol.pausa(); }
		else if (nChar == VK_LEFT || nChar == VK_RIGHT) {
			// Ordenem les cinc fitxes del jugador actual d'esquerra a dreta (X creixent).
			// La fletxa dreta avanca cap a la dreta i l'esquerra cap a l'esquerra.
			if (futbol.disponible() && !futbol.ratoliCarrega) {
				int ordre[5];
				const int primera = (futbol.torn == 1) ? 1 : 6;
				for (int i = 0; i < 5; ++i) ordre[i] = primera + i;
				for (int i = 0; i < 4; ++i) {
					for (int j = i + 1; j < 5; ++j) {
						if (futbol.p[ordre[j]].x < futbol.p[ordre[i]].x) {
							const int temporal = ordre[i]; ordre[i] = ordre[j]; ordre[j] = temporal;
						}
					}
				}
				int posicio = -1;
				for (int i = 0; i < 5; ++i) if (ordre[i] == futbol.seleccio) posicio = i;
				if (posicio < 0) posicio = (nChar == VK_RIGHT) ? -1 : 5;
				posicio = (posicio + (nChar == VK_RIGHT ? 1 : 4)) % 5;
				futbol.seleccio = ordre[posicio];
				const auto& fitxa = futbol.p[futbol.seleccio];
				futbol.angle = std::atan2(futbol.p[0].y - fitxa.y, futbol.p[0].x - fitxa.x);
				m_futbolFitxaSeleccionada = true;
			}
			InvalidateRect(NULL, false);
			return;
		}
		else if (nChar == '1' || nChar == '2') { futbol.camera = nChar - '0'; InvalidateRect(NULL, false); return; }
		else if (nChar != 'F') { InvalidateRect(NULL, false); return; }
	}
	if (objecte == BILLAR && !MenuActiu() && modeJocActual == MODE_CLASSIC && nChar == VK_SPACE)
	{
		ActualitzaEspaiClassic(true);
		return;
	}
	if (objecte == BILLAR && nChar == 'F') { OnVistaFullScreen(); return; }
	if (MenuActiu())
	{
		if (nChar == 'F') OnVistaFullScreen();
		else if (!(nFlags & 0x4000) || (nChar != VK_RETURN && nChar != VK_SPACE && nChar != VK_ESCAPE && nChar != VK_BACK && nChar != 'H')) ExecutaAccioMenu(m_menu.TeclaPremuda(nChar));
		InvalidateRect(NULL, false);
		return;
	}
	if (objecte == BILLAR && nChar == VK_ESCAPE)
	{
		m_enMenu = true;
		m_pausa = true;
		carregantTir = false;
		m_arrossegantBlanca = false;
		m_carregantEspai = false;
		if (::GetCapture() == m_hWnd) ReleaseCapture();
		m_menu.MostraPausa();
		InvalidateRect(NULL, false);
		return;
	}

	if (objecte == BILLAR)
	{
		if (modeJocActual == MODE_ESCACS && nChar == 'C') {
			if (!BolesAturadesBillar() || animantTir || carregantTir || m_carregantEspai || partidaDosJugadors.tirEnCurs()) return;
			passeigEscacs = !passeigEscacs;
			modeCameraBillar = passeigEscacs;
			m_tornarCameraTir = false; ratoliInicialitzat = false; m_ButoEAvall = false;
			InvalidateRect(NULL, false); return;
		}
		if (passeigEscacs && nChar != '1' && nChar != '2') {
			glm::vec3 f(std::cos(anglePasseig), std::sin(anglePasseig), 0.0f);
			glm::vec3 r(f.y, -f.x, 0.0f);
			glm::vec3 candidat = ullEscacs;
			if (nChar == 'W') candidat += f * 0.32f;
			if (nChar == 'S') candidat -= f * 0.32f;
			if (nChar == 'A') candidat -= r * 0.32f;
			if (nChar == 'D') candidat += r * 0.32f;
			if (nChar == VK_LEFT) anglePasseig += 0.08f;
			if (nChar == VK_RIGHT) anglePasseig -= 0.08f;
			if (nChar == VK_UP) pitchPasseig = (std::min)(0.8f, pitchPasseig + 0.06f);
			if (nChar == VK_DOWN) pitchPasseig = (std::max)(-0.8f, pitchPasseig - 0.06f);
			if (std::abs(candidat.x) < 11.0f && std::abs(candidat.y) < 7.0f && (std::abs(candidat.x) > 5.7f || std::abs(candidat.y) > 3.3f)) ullEscacs = candidat;
			InvalidateRect(NULL, false); return;
		}
		if (nChar == '1')
		{
			OnCameraTir();
			return;
		}
		if (nChar == '2')
		{
			m_tornarCameraTir = false;
			OnCameraSuperior();
			return;
		}
		if (nChar == 'V')
		{
			m_tornarCameraTir = false;
			modeCameraBillar = !modeCameraBillar;
			ratoliInicialitzat = false;
			m_ButoEAvall = false;
			if (carregantTir)
			{
				carregantTir = false;
				if (::GetCapture() == m_hWnd) ReleaseCapture();
			}
			if (modeCameraBillar)
				mobil = true;
			InvalidateRect(NULL, false);
			return;
		}
		if (nChar == 'R')
		{
			ReiniciaBolesBillar();
			InvalidateRect(NULL, false);
			return;
		}
		if (modeJocActual == MODE_CLASSIC && partidaDosJugadors.blancaEnMa() &&
			nChar == VK_RETURN && bolaBlancaActiva && BolesAturadesBillar() && !m_arrossegantBlanca) {
			if (PotMoureBlanca(posicioBolaBlancaX, posicioBolaBlancaY)) {
				partidaDosJugadors.confirmaBlanca();
				InvalidateRect(NULL, false);
			}
			return;
		}
		if (partidaDosJugadors.blancaEnMa() && bolaBlancaActiva &&
			BolesAturadesBillar() && !animantTir &&
			(modeJocActual != MODE_CLASSIC || (!m_carregantEspai && !m_arrossegantBlanca)) &&
			(nChar == 'I' || nChar == 'J' || nChar == 'K' || nChar == 'L'))
		{
			const float x = -3.0f;
			float y = posicioBolaBlancaY;
			const float pas = 0.14f;
			if (nChar == 'I' || nChar == 'L') y += pas;
			if (nChar == 'K' || nChar == 'J') y -= pas;
			if (PotMoureBlanca(x, y))
			{
				posicioBolaBlancaX = x;
				posicioBolaBlancaY = y;
				InvalidateRect(NULL, false);
			}
			return;
		}
		if (nChar == 'A' || nChar == VK_LEFT || nChar == 'D' || nChar == VK_RIGHT)
		{
			if (BolesAturadesBillar() && !animantTir && !carregantTir)
			{
				angleTac += (nChar == 'A' || nChar == VK_LEFT) ? 0.075f : -0.075f;
				InvalidateRect(NULL, false);
			}
			return;
		}
		if (nChar == VK_SPACE)
		{
			if (!m_carregantEspai && !carregantTir && !animantTir &&
				bolaBlancaActiva && BolesAturadesBillar() && partidaDosJugadors.potTirar())
			{
				m_carregantEspai = true;
				m_tempsCarregaEspai = 0.0f;
				velocitatTacPunta = 0.65f;
				InvalidateRect(NULL, false);
			}
			return;
		}
	}
	// TODO: Agregue aquí su código de controlador de mensajes o llame al valor predeterminado
	const double incr = 0.025f;
	double modul = 0;
	GLdouble vdir[3] = { 0, 0, 0 };

	if (nChar == 'F') this->OnVistaFullScreen();	// Activació-Desactivació Full Screen
	else if (objecte == C_BEZIER || objecte == C_BSPLINE || objecte == C_LEMNISCATA || objecte == C_HERMITTE
		|| objecte == C_CATMULL_ROM) Teclat_PasCorbes(nChar, nRepCnt);
	else if ((objecte == ROBOT) && ((nChar == 'R' || nChar == 'r') || (sw_robot))) // Canvi dels angles del robot per teclat
	{
		if (nChar == 'R' || nChar == 'r') sw_robot = !sw_robot;
		if (sw_robot && sh_rmov) Teclat_RobotMA(nChar, nRepCnt);
		else Teclat_RobotMB(nChar, nRepCnt);
	}

	else if ((sw_grid) && ((grid.x) || (grid.y) || (grid.z))) Teclat_Grid(nChar, nRepCnt);
	else if (((nChar == 'G') || (nChar == 'g')) && ((grid.x) || (grid.y) || (grid.z))) sw_grid = !sw_grid;
	else if ((!pan) && (!transf) && (camera != CAM_NAVEGA))
	{
		if (!sw_color) Teclat_ColorFons(nChar, nRepCnt);
		else Teclat_ColorObjecte(nChar, nRepCnt);
	}
	else {
		if (transf)
		{
			if (rota) Teclat_TransRota(nChar, nRepCnt);
			else if (trasl) Teclat_TransTraslada(nChar, nRepCnt);
			else if (escal) Teclat_TransEscala(nChar, nRepCnt);
		}
		else if (pan) Teclat_Pan(nChar, nRepCnt);
		else if (camera == CAM_NAVEGA) Teclat_Navega(nChar, nRepCnt);
		else if (!sw_color) Teclat_ColorFons(nChar, nRepCnt);
		else Teclat_ColorObjecte(nChar, nRepCnt);
	}

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);

	CView::OnKeyDown(nChar, nRepCnt, nFlags);
}

void CEntornVGIView::OnKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags)
{
	if (objecte == BILLAR && modeJocActual == MODE_FUTBOL) return;
	if (objecte == BILLAR && modeJocActual == MODE_CLASSIC && nChar == VK_SPACE)
	{
		if (MenuActiu()) { espaiClassicBloquejat = true; m_carregantEspai = false; }
		else ActualitzaEspaiClassic(false);
		return;
	}
	if (objecte == BILLAR && nChar == VK_SPACE)
	{
		if (m_carregantEspai)
		{
			m_carregantEspai = false;
			ComencaTirBillar();
		}
		return;
	}
	CView::OnKeyUp(nChar, nRepCnt, nFlags);
}

// Teclat_ColorObjecte: Teclat pels canvis de color de l'objecte per teclat.
void CEntornVGIView::Teclat_ColorObjecte(UINT nChar, UINT nRepCnt)
{
	const double incr = 0.025f;

	// FRACTAL: Canvi resolució del fractal pe tecles '+' i'-'
	if (objecte == O_FRACTAL)
	{
		if (nChar == 109) // Caràcter '-' 
		{
			pas = pas * 2;
			if (pas > 64) pas = 64;
			sw_il = true;
		}
		else if (nChar == 107) // Caràcter '+' 
		{
			pas = pas / 2;
			if (pas < 1) pas = 1;
			sw_il = true;
		}
	}
	//	else 
	if (nChar == VK_DOWN)
	{
		if (fonsR) {
			col_obj.r -= nRepCnt * incr;
			if (col_obj.r < 0.0) col_obj.r = 0.0;
		}
		if (fonsG) {
			col_obj.g -= nRepCnt * incr;
			if (col_obj.g < 0.0) col_obj.g = 0.0;
		}
		if (fonsB) {
			col_obj.b -= nRepCnt * incr;
			if (col_obj.b < 0.0) col_obj.b = 0.0;
		}
	}
	else if (nChar == VK_UP)
	{
		if (fonsR) {
			col_obj.r += nRepCnt * incr;
			if (col_obj.r > 1.0) col_obj.r = 1.0;
		}
		if (fonsG) {
			col_obj.g += nRepCnt * incr;
			if (col_obj.g > 1.0) col_obj.g = 1.0;
		}
		if (fonsB) {
			col_obj.b += nRepCnt * incr;
			if (col_obj.b > 1.0) col_obj.b = 1.0;
		}
	}
	else if (nChar == VK_SPACE)
	{
		if ((fonsR) && (fonsG) && (fonsB))
		{
			fonsG = false;
			fonsB = false;
		}
		else if ((fonsR) && (fonsG))
		{
			fonsG = false;
			fonsB = true;
		}
		else if ((fonsR) && (fonsB)) {
			fonsR = false;
			fonsG = true;
		}
		else if ((fonsG) && (fonsB))	fonsR = true;
		else if (fonsR) {
			fonsR = false;
			fonsG = true;
		}
		else if (fonsG) {
			fonsG = false;
			fonsB = true;
		}
		else if (fonsB) {
			fonsR = true;
			fonsG = true;
			fonsB = false;
		}
	}
	else if ((nChar == 'o') || (nChar == 'O')) sw_color = !sw_color;
	else if ((nChar == 'b') || (nChar == 'B')) sw_color = !sw_color;
}


// Teclat_ColorFons: Teclat pels canvis del color de fons.
void CEntornVGIView::Teclat_ColorFons(UINT nChar, UINT nRepCnt)
{
	const double incr = 0.025f;

	// FRACTAL: Canvi resolució del fractal pe tecles '+' i'-'
	if (objecte == O_FRACTAL)
	{
		if (nChar == 109) // Caràcter '-' 
		{
			pas = pas * 2;
			if (pas > 64) pas = 64;
			sw_il = true;
		}
		else if (nChar == 107) // Caràcter '+' 
		{
			pas = pas / 2;
			if (pas < 1) pas = 1;
			sw_il = true;
		}
	}
	//	else 
	if (nChar == VK_DOWN)
	{
		if (fonsR)
		{
			c_fons.r -= nRepCnt * incr;
			if (c_fons.r < 0.0) c_fons.r = 0.0;
		}
		if (fonsG) {
			c_fons.g -= nRepCnt * incr;
			if (c_fons.g < 0.0) c_fons.g = 0.0;
		}
		if (fonsB) {
			c_fons.b -= nRepCnt * incr;
			if (c_fons.b < 0.0) c_fons.b = 0.0;
		}
	}
	else if (nChar == VK_UP)
	{
		if (fonsR) {
			c_fons.r += nRepCnt * incr;
			if (c_fons.r > 1.0) c_fons.r = 1.0;
		}
		if (fonsG) {
			c_fons.g += nRepCnt * incr;
			if (c_fons.g > 1.0) c_fons.g = 1.0;
		}
		if (fonsB) {
			c_fons.b += nRepCnt * incr;
			if (c_fons.b > 1.0) c_fons.b = 1.0;
		}
	}
	else if (nChar == VK_SPACE)
	{
		if ((fonsR) && (fonsG) && (fonsB)) {
			fonsG = false;
			fonsB = false;
		}
		else if ((fonsR) && (fonsG)) {
			fonsG = false;
			fonsB = true;
		}
		else if ((fonsR) && (fonsB)) {
			fonsR = false;
			fonsG = true;
		}
		else if ((fonsG) && (fonsB)) fonsR = true;
		else if (fonsR) {
			fonsR = false;
			fonsG = true;
		}
		else if (fonsG) {
			fonsG = false;
			fonsB = true;
		}
		else if (fonsB) {
			fonsR = true;
			fonsG = true;
			fonsB = false;
		}
	}
	else if ((nChar == 'o') || (nChar == 'O')) sw_color = !sw_color;
	else if ((nChar == 'b') || (nChar == 'B')) sw_color = sw_color;
}

// Teclat_Navega: Teclat pels moviments de navegació.
void CEntornVGIView::Teclat_Navega(UINT nChar, UINT nRepCnt)
{
	GLdouble vdir[3] = { 0, 0, 0 };
	double modul = 0;

	// Entorn VGI: Controls de moviment de navegació
	vdir[0] = n[0] - opvN.x;
	vdir[1] = n[1] - opvN.y;
	vdir[2] = n[2] - opvN.z;
	modul = sqrt(vdir[0] * vdir[0] + vdir[1] * vdir[1] + vdir[2] * vdir[2]);
	vdir[0] = vdir[0] / modul;
	vdir[1] = vdir[1] / modul;
	vdir[2] = vdir[2] / modul;
	switch (nChar)
	{
		// Tecla cursor amunt segons configuració eixos en Polars
	case VK_UP:
		if (Vis_Polar == POLARZ)
		{  // (X,Y,Z)
			opvN.x += nRepCnt * fact_pan * vdir[0];
			opvN.y += nRepCnt * fact_pan * vdir[1];
			n[0] += nRepCnt * fact_pan * vdir[0];
			n[1] += nRepCnt * fact_pan * vdir[1];
		}
		else if (Vis_Polar == POLARY)
		{ //(X,Y,Z) --> (Z,X,Y)
			opvN.x += nRepCnt * fact_pan * vdir[0];
			opvN.z += nRepCnt * fact_pan * vdir[2];
			n[0] += nRepCnt * fact_pan * vdir[0];
			n[2] += nRepCnt * fact_pan * vdir[2];
		}
		else if (Vis_Polar == POLARX)
		{	//(X,Y,Z) --> (Y,Z,X)
			opvN.y += nRepCnt * fact_pan * vdir[1];
			opvN.z += nRepCnt * fact_pan * vdir[2];
			n[1] += nRepCnt * fact_pan * vdir[1];
			n[2] += nRepCnt * fact_pan * vdir[2];
		}
		break;

		// Tecla cursor avall segons configuració eixos en Polars
	case VK_DOWN:
		if (Vis_Polar == POLARZ)
		{	// (X,Y,Z)
			opvN.x -= nRepCnt * fact_pan * vdir[0];
			opvN.y -= nRepCnt * fact_pan * vdir[1];
			n[0] -= nRepCnt * fact_pan * vdir[0];
			n[1] -= nRepCnt * fact_pan * vdir[1];
		}
		else if (Vis_Polar == POLARY)
		{ //(X,Y,Z) --> (Z,X,Y)
			opvN.x -= nRepCnt * fact_pan * vdir[0];
			opvN.z -= nRepCnt * fact_pan * vdir[2];
			n[0] -= nRepCnt * fact_pan * vdir[0];
			n[2] -= nRepCnt * fact_pan * vdir[2];
		}
		else if (Vis_Polar == POLARX)
		{ //(X,Y,Z) --> (Y,Z,X)
			opvN.y -= nRepCnt * fact_pan * vdir[1];
			opvN.z -= nRepCnt * fact_pan * vdir[2];
			n[1] -= nRepCnt * fact_pan * vdir[1];
			n[2] -= nRepCnt * fact_pan * vdir[2];
		}
		break;

		// Tecla cursor esquerra segons configuració eixos en Polars
	case VK_LEFT:
		angleZ = +nRepCnt * fact_pan;
		if (Vis_Polar == POLARZ)
		{	// (X,Y,Z)
			n[0] = vdir[0]; // n[0] - opvN.x;
			n[1] = vdir[1]; // n[1] - opvN.y;
			n[0] = n[0] * cos(angleZ * PI / 180.0) - n[1] * sin(angleZ * PI / 180.0);
			n[1] = n[0] * sin(angleZ * PI / 180.0) + n[1] * cos(angleZ * PI / 180.0);
			n[0] = n[0] + opvN.x;
			n[1] = n[1] + opvN.y;
		}
		else if (Vis_Polar == POLARY)
		{	//(X,Y,Z) --> (Z,X,Y)
			n[2] = vdir[2]; // n[2] - opvN.z;
			n[0] = vdir[0]; // n[0] - opvN.x;
			n[2] = n[2] * cos(angleZ * PI / 180.0) - n[0] * sin(angleZ * PI / 180.0);
			n[0] = n[2] * sin(angleZ * PI / 180.0) + n[0] * cos(angleZ * PI / 180.0);
			n[2] = n[2] + opvN.z;
			n[0] = n[0] + opvN.x;
		}
		else if (Vis_Polar == POLARX)
		{	//(X,Y,Z) --> (Y,Z,X)
			n[1] = vdir[1]; // n[1] - opvN.y;
			n[2] = vdir[2]; // n[2] - opvN.z;
			n[1] = n[1] * cos(angleZ * PI / 180.0) - n[2] * sin(angleZ * PI / 180.0);
			n[2] = n[1] * sin(angleZ * PI / 180.0) + n[2] * cos(angleZ * PI / 180.0);
			n[1] = n[1] + opvN.y;
			n[2] = n[2] + opvN.z;
		}
		break;

		// Tecla cursor dret segons configuració eixos en Polars
	case VK_RIGHT:
		angleZ = 360 - nRepCnt * fact_pan;
		if (Vis_Polar == POLARZ)
		{	// (X,Y,Z)
			n[0] = vdir[0]; // n[0] - opvN.x;
			n[1] = vdir[1]; // n[1] - opvN.y;
			n[0] = n[0] * cos(angleZ * PI / 180.0) - n[1] * sin(angleZ * PI / 180.0);
			n[1] = n[0] * sin(angleZ * PI / 180.0) + n[1] * cos(angleZ * PI / 180.0);
			n[0] = n[0] + opvN.x;
			n[1] = n[1] + opvN.y;
		}
		else if (Vis_Polar == POLARY)
		{	//(X,Y,Z) --> (Z,X,Y)
			n[2] = vdir[2]; // n[2] - opvN.z;
			n[0] = vdir[0]; // n[0] - opvN.x;
			n[2] = n[2] * cos(angleZ * PI / 180) - n[0] * sin(angleZ * PI / 180);
			n[0] = n[2] * sin(angleZ * PI / 180) + n[0] * cos(angleZ * PI / 180);
			n[2] = n[2] + opvN.z;
			n[0] = n[0] + opvN.x;
		}
		else if (Vis_Polar == POLARX)
		{	//(X,Y,Z) --> (Y,Z,X)
			n[1] = vdir[1]; // n[1] - opvN.y;
			n[2] = vdir[2]; // n[2] - opvN.z;
			n[1] = n[1] * cos(angleZ * PI / 180.0) - n[2] * sin(angleZ * PI / 180.0);
			n[2] = n[1] * sin(angleZ * PI / 180.0) + n[2] * cos(angleZ * PI / 180.0);
			n[1] = n[1] + opvN.y;
			n[2] = n[2] + opvN.z;
		}
		break;

		// Tecla Inicio segons configuració eixos en Polars
	case VK_HOME:
		if (Vis_Polar == POLARZ) {
			opvN.z += nRepCnt * fact_pan;
			n[2] += nRepCnt * fact_pan;
		}
		else if (Vis_Polar == POLARY) {
			opvN.y += nRepCnt * fact_pan;
			n[1] += nRepCnt * fact_pan;
		}
		else if (Vis_Polar == POLARX) {
			opvN.x += nRepCnt * fact_pan;
			n[0] += nRepCnt * fact_pan;
		}
		break;

		// Tecla 7 NUMERIC KEYPAD: Inicio segons configuració eixos en Polars
	case VK_NUMPAD7:
		if (Vis_Polar == POLARZ) {
			opvN.z += nRepCnt * fact_pan;
			n[2] += nRepCnt * fact_pan;
		}
		else if (Vis_Polar == POLARY) {
			opvN.y += nRepCnt * fact_pan;
			n[1] += nRepCnt * fact_pan;
		}
		else if (Vis_Polar == POLARX) {
			opvN.x += nRepCnt * fact_pan;
			n[0] += nRepCnt * fact_pan;
		}
		break;

		// Tecla Fin segons configuració eixos en Polars
	case VK_END:
		if (Vis_Polar == POLARZ) {
			opvN.z -= nRepCnt * fact_pan;
			n[2] -= nRepCnt * fact_pan;
		}
		else if (Vis_Polar == POLARY) {
			opvN.y -= nRepCnt * fact_pan;
			n[1] -= nRepCnt * fact_pan;
		}
		else if (Vis_Polar == POLARX) {
			opvN.x -= nRepCnt * fact_pan;
			n[0] -= nRepCnt * fact_pan;
		}
		break;

		// Tecla 1 NUMERIC KEYPAD: Fin segons configuració eixos en Polars
	case VK_NUMPAD1:
		if (Vis_Polar == POLARZ) {
			opvN.z -= nRepCnt * fact_pan;
			n[2] -= nRepCnt * fact_pan;
		}
		else if (Vis_Polar == POLARY) {
			opvN.y -= nRepCnt * fact_pan;
			n[1] -= nRepCnt * fact_pan;
		}
		else if (Vis_Polar == POLARX) {
			opvN.x -= nRepCnt * fact_pan;
			n[0] -= nRepCnt * fact_pan;
		}
		break;

		// Tecla PgUp
	case VK_PRIOR:
		fact_pan /= 2;
		if (fact_pan < 0.125) fact_pan = 0.125;
		break;

		// Tecla PgUp - NUMERIC KEYPAD
	case VK_NUMPAD9:
		fact_pan /= 2;
		if (fact_pan < 0.125) fact_pan = 0.125;
		break;

		// Tecla PgDown
	case VK_NEXT:
		fact_pan *= 2;
		if (fact_pan > 2048) fact_pan = 2048;
		break;

		// Tecla PgDown - NUEMRIC KEYPAD
	case VK_NUMPAD3:
		fact_pan *= 2;
		if (fact_pan > 2048) fact_pan = 2048;
		break;

	default:
		if (transf)
		{
			if (rota) Teclat_TransRota(nChar, nRepCnt);
			else if (trasl) Teclat_TransTraslada(nChar, nRepCnt);
			else if (escal) Teclat_TransEscala(nChar, nRepCnt);
		}
		else if (pan) Teclat_Pan(nChar, nRepCnt);
		else if (!sw_color) Teclat_ColorFons(nChar, nRepCnt);
		else Teclat_ColorObjecte(nChar, nRepCnt);
		break;
	}
}


// Teclat_Pan: Teclat pels moviments de Pan.
void CEntornVGIView::Teclat_Pan(UINT nChar, UINT nRepCnt)
{
	switch (nChar)
	{
		// Tecla cursor amunt
	case VK_UP:
		tr_cpv.y -= nRepCnt * fact_pan;
		if (tr_cpv.y < -100000.0) tr_cpv.y = 100000.0;
		break;

		// Tecla cursor avall
	case VK_DOWN:
		tr_cpv.y += nRepCnt * fact_pan;
		if (tr_cpv.y > 100000.0) tr_cpv.y = 100000.0;
		break;

		// Tecla cursor esquerra
	case VK_LEFT:
		tr_cpv.x += nRepCnt * fact_pan;
		if (tr_cpv.x > 100000.0) tr_cpv.x = 100000.0;
		break;

		// Tecla cursor dret
	case VK_RIGHT:
		tr_cpv.x -= nRepCnt * fact_pan;
		if (tr_cpv.x < -100000.0) tr_cpv.x = 100000.0;
		break;

		// Tecla PgUp
	case VK_PRIOR:
		fact_pan /= 2.0;
		if (fact_pan < 0.125) fact_pan = 0.125;
		break;

		// Tecla PgUp, 9 NUMERIC KEYPAD
	case VK_NUMPAD9:
		fact_pan /= 2.0;
		if (fact_pan < 0.125) fact_pan = 0.125;
		break;

		// Tecla PgDown
	case VK_NEXT:
		fact_pan *= 2.0;
		if (fact_pan > 2048) fact_pan = 2048;
		break;

		// Tecla PgDown, 3 NUMERIC KEYPAD
	case VK_NUMPAD3:
		fact_pan *= 2.0;
		if (fact_pan > 2048) fact_pan = 2048;
		break;

		// Tecla Insert: Fixar el desplaçament de pantalla (pan)
	case VK_INSERT:
		// Acumular desplaçaments de pan (tr_cpv) en variables fixes (tr_cpvF).
		tr_cpvF.x += tr_cpv.x;		tr_cpv.x = 0.0;
		if (tr_cpvF.x > 100000.0) tr_cpvF.x = 100000.0;
		tr_cpvF.y += tr_cpv.y;		tr_cpv.y = 0.0;
		if (tr_cpvF.y > 100000.0) tr_cpvF.y = 100000.0;
		tr_cpvF.z += tr_cpv.z;		tr_cpv.z = 0.0;
		if (tr_cpvF.z > 100000.0) tr_cpvF.z = 100000.0;
		break;

		// Tecla 0 NUMERIC KEYPAD: Insert: Fixar el desplaçament de pantalla (pan)
	case VK_NUMPAD0:
		// Acumular desplaçaments de pan (tr_cpv) en variables fixes (tr_cpvF).
		tr_cpvF.x += tr_cpv.x;			tr_cpv.x = 0.0;
		if (tr_cpvF.x > 100000.0) tr_cpvF.x = 100000.0;
		tr_cpvF.y += tr_cpv.y;			tr_cpv.y = 0.0;
		if (tr_cpvF.y > 100000.0) tr_cpvF.y = 100000.0;
		tr_cpvF.z += tr_cpv.z;			tr_cpv.z = 0.0;
		if (tr_cpvF.z > 10000.00) tr_cpvF.z = 100000.0;
		break;

		// Tecla 0: Insert: Fixar el desplaçament de pantalla (pan)
	case '0':
		// Acumular desplaçaments de pan (tr_cpv) en variables fixes (tr_cpvF).
		tr_cpvF.x += tr_cpv.x;		tr_cpv.x = 0.0;
		if (tr_cpvF.x > 100000.0) tr_cpvF.x = 100000.0;
		tr_cpvF.y += tr_cpv.y;		tr_cpv.y = 0.0;
		if (tr_cpvF.y > 100000.0) tr_cpvF.y = 100000.0;
		tr_cpvF.z += tr_cpv.z;		tr_cpv.z = 0.0;
		if (tr_cpvF.z > 100000.0) tr_cpvF.z = 100000.0;
		break;

		// Tecla Delete: Inicialitzar el desplaçament de pantalla (pan)
	case VK_DELETE:
		// Inicialitzar els valors de pan tant de la variable tr_cpv com de la tr_cpvF.
		tr_cpv.x = 0.0;			tr_cpv.y = 0.0;			tr_cpv.z = 0.0;
		tr_cpvF.x = 0.0;		tr_cpvF.y = 0.0;		tr_cpvF.z = 0.0;
		break;

	default:
		if (transf)
		{
			if (rota) Teclat_TransRota(nChar, nRepCnt);
			else if (trasl) Teclat_TransTraslada(nChar, nRepCnt);
			else if (escal) Teclat_TransEscala(nChar, nRepCnt);
		}
		else if (camera == CAM_NAVEGA) Teclat_Navega(nChar, nRepCnt);
		else if (!sw_color) Teclat_ColorFons(nChar, nRepCnt);
		else Teclat_ColorObjecte(nChar, nRepCnt);
		break;
	}
}

// Teclat_TransEscala: Teclat pels canvis del valor d'escala per X,Y,Z.
void CEntornVGIView::Teclat_TransEscala(UINT nChar, UINT nRepCnt)
{
	switch (nChar)
	{
		// Modificar vector d'Escalatge per teclat (actiu amb Escalat únicament)
			// Tecla '+' NUMERIC KEYPAD  (augmentar tot l'escalat)
	case VK_ADD: // 107:
		TG.VScal.x = TG.VScal.x * 2.0;
		if (TG.VScal.x > 8192.0) TG.VScal.x = 8192.0;
		TG.VScal.y = TG.VScal.y * 2.0;
		if (TG.VScal.y > 8192.0) TG.VScal.y = 8192.0;
		TG.VScal.z = TG.VScal.z * 2.0;
		if (TG.VScal.z > 8192.0) TG.VScal.z = 8192.0;
		break;

		// Modificar vector d'Escalatge per teclat (actiu amb Escalat únicament)
	// Tecla '+' (augmentar tot l'escalat)
	case '+':
		TG.VScal.x = TG.VScal.x * 2.0;
		if (TG.VScal.x > 8192.0) TG.VScal.x = 8192.0;
		TG.VScal.y = TG.VScal.y * 2.0;
		if (TG.VScal.y > 8192.0) TG.VScal.y = 8192.0;
		TG.VScal.z = TG.VScal.z * 2.0;
		if (TG.VScal.z > 8192.0) TG.VScal.z = 8192.0;
		break;

		// Tecla '-' (disminuir tot l'escalat)
	case VK_SUBTRACT: // 109:
		TG.VScal.x = TG.VScal.x / 2.0;
		if (TG.VScal.x < 0.125) TG.VScal.x = 0.125;
		TG.VScal.y = TG.VScal.y / 2.0;
		if (TG.VScal.y < 0.125) TG.VScal.y = 0.125;
		TG.VScal.z = TG.VScal.z / 2.0;
		if (TG.VScal.z < 0.125) TG.VScal.z = 0.125;
		break;

		// Tecla cursor amunt ('8') - NUMERIC KEYPAD
	case VK_NUMPAD8: // 104:
		TG.VScal.x = TG.VScal.x * 2.0;
		if (TG.VScal.x > 8192.0) TG.VScal.x = 8192.0;
		break;

		// Tecla cursor amunt ('8')
	case '8':
		TG.VScal.x = TG.VScal.x * 2.0;
		if (TG.VScal.x > 8192.0) TG.VScal.x = 8192.0;
		break;

		// Tecla cursor avall ('2') - NUMERIC KEYPAD
	case VK_NUMPAD2: // 98:
		TG.VScal.x = TG.VScal.x / 2.0;
		if (TG.VScal.x < 0.125) TG.VScal.x = 0.125;
		break;

		// Tecla cursor avall ('2')
	case '2':
		TG.VScal.x = TG.VScal.x / 2.0;
		if (TG.VScal.x < 0.125) TG.VScal.x = 0.125;
		break;

		// Tecla cursor esquerra ('4') - NUMERIC KEYPAD
	case VK_NUMPAD4: // 100:
		TG.VScal.y = TG.VScal.y / 2.0;
		if (TG.VScal.y < 0.125) TG.VScal.y = 0.125;
		break;

		// Tecla cursor esquerra ('4')
	case '4':
		TG.VScal.y = TG.VScal.y / 2.0;
		if (TG.VScal.y < 0.125) TG.VScal.y = 0.125;
		break;

		// Tecla cursor dret ('6') - NUMERIC KEYPAD
	case VK_NUMPAD6: // 102:
		TG.VScal.y = TG.VScal.y * 2.0;
		if (TG.VScal.y > 8192.0) TG.VScal.y = 8192.0;
		break;

		// Tecla cursor dret ('6')
	case '6':
		TG.VScal.y = TG.VScal.y * .02;
		if (TG.VScal.y > 8192.0) TG.VScal.y = 8192.0;
		break;

		// Tecla HOME ('7') - NUMERIC KEYPAD
	case 103:
		TG.VScal.z = TG.VScal.z * 2.0;
		if (TG.VScal.z > 8192.0) TG.VScal.z = 8192.0;
		break;

		// Tecla HOME
	case VK_HOME:
		TG.VScal.z = TG.VScal.z * 2.0;
		if (TG.VScal.z > 8192.0) TG.VScal.z = 8192.0;
		break;

		// Tecla HOME ('7')
	case '7':
		TG.VScal.z = TG.VScal.z * 2.0;
		if (TG.VScal.z > 8192.0) TG.VScal.z = 8192.0;
		break;

		// Tecla END ('1') - NUMERIC KEYPAD
	case VK_NUMPAD1: // 97:
		TG.VScal.z = TG.VScal.z / 2.0;
		if (TG.VScal.z < 0.125) TG.VScal.z = 0.125;
		break;

		// Tecla END ('1')
	case '1':
		TG.VScal.z = TG.VScal.z / 2.0;
		if (TG.VScal.z < 0.125) TG.VScal.z = 0.125;
		break;

		// Tecla INSERT
	case VK_INSERT:
		// Acumular transformacions Geomètriques (variable TG) i de pan en variables fixes (variable TGF)
		TGF.VScal.x *= TG.VScal.x;	TGF.VScal.y *= TG.VScal.y; TGF.VScal.z *= TG.VScal.z;
		if (TGF.VScal.x > 8192.0) TGF.VScal.x = 8192.0;		if (TG.VScal.x < 0.125) TG.VScal.x = 0.125;
		if (TGF.VScal.y > 8192.0) TGF.VScal.y = 8192.0;		if (TG.VScal.y < 0.125) TG.VScal.y = 0.125;
		if (TGF.VScal.z > 8192.0) TGF.VScal.z = 8192.0;		if (TG.VScal.z < 0.125) TG.VScal.z = 0.125;
		TG.VScal.x = 1.0;				TG.VScal.y = 1.0;			TG.VScal.z = 1.0;
		TGF.VRota.x += TG.VRota.x;	TGF.VRota.y += TG.VRota.y; TGF.VRota.z += TG.VRota.z;
		if (TGF.VRota.x >= 360) TGF.VRota.x -= 360.0; 		if (TGF.VRota.x < 0.0) TGF.VRota.x += 360.0;
		if (TGF.VRota.y >= 360) TGF.VRota.y -= 360.0;		if (TGF.VRota.y < 0.0) TGF.VRota.y += 360.0;
		if (TGF.VRota.z >= 360) TGF.VRota.z -= 360.0;		if (TGF.VRota.z < 0.0) TGF.VRota.z += 360.0;
		TG.VRota.x = 0.0;				TG.VRota.y = 0.0;			TG.VRota.z = 0.0;
		TGF.VTras.x += TG.VTras.x;	TGF.VTras.y += TG.VTras.y; TGF.VTras.z += TG.VTras.z;
		if (TGF.VTras.x < -100000.0) TGF.VTras.x = 100000.0;	if (TGF.VTras.x > 10000.0) TGF.VTras.x = 100000.0;
		if (TGF.VTras.y < -100000.0) TGF.VTras.y = 100000.0;	if (TGF.VTras.y > 10000.0) TGF.VTras.y = 100000.0;
		if (TGF.VTras.z < -100000.0) TGF.VTras.z = 100000.0;	if (TGF.VTras.z > 10000.0) TGF.VTras.z = 100000.0;
		TG.VTras.x = 0.0;		TG.VTras.y = 0.0;		TG.VTras.z = 0.0;
		break;

		// Tecla 0 NUMERIC KEYPAD, INSERT
	case VK_NUMPAD0:
		// Acumular transformacions Geomètriques (variable TG) i de pan en variables fixes (variable TGF)
		TGF.VScal.x *= TG.VScal.x;	TGF.VScal.y *= TG.VScal.y; TGF.VScal.z *= TG.VScal.z;
		if (TGF.VScal.x > 8192.0) TGF.VScal.x = 8192.0;		if (TG.VScal.x < 0.125) TG.VScal.x = 0.125;
		if (TGF.VScal.y > 8192.0) TGF.VScal.y = 8192.0;		if (TG.VScal.y < 0.125) TG.VScal.y = 0.125;
		if (TGF.VScal.z > 8192.0) TGF.VScal.z = 8192.0;		if (TG.VScal.z < 0.125) TG.VScal.z = 0.125;
		TG.VScal.x = 1.0;				TG.VScal.y = 1.0;		TG.VScal.z = 1.0;
		TGF.VRota.x += TG.VRota.x;	TGF.VRota.y += TG.VRota.y; TGF.VRota.z += TG.VRota.z;
		if (TGF.VRota.x >= 360.0) TGF.VRota.x -= 360.0; 		if (TGF.VRota.x < 0.0) TGF.VRota.x += 360.0;
		if (TGF.VRota.y >= 360.0) TGF.VRota.y -= 360.0;		if (TGF.VRota.y < 0.0) TGF.VRota.y += 360.0;
		if (TGF.VRota.z >= 360.0) TGF.VRota.z -= 360.0;		if (TGF.VRota.z < 0.0) TGF.VRota.z += 360.0;
		TG.VRota.x = 0.0;				TG.VRota.y = 0.0;		TG.VRota.z = 0.0;
		TGF.VTras.x += TG.VTras.x;	TGF.VTras.y += TG.VTras.y; TGF.VTras.z += TG.VTras.z;
		if (TGF.VTras.x < -100000.0) TGF.VTras.x = 100000.0;		if (TGF.VTras.x > 10000) TGF.VTras.x = 100000.0;
		if (TGF.VTras.y < -100000)		TGF.VTras.y = 100000;		if (TGF.VTras.y > 10000) TGF.VTras.y = 100000;
		if (TGF.VTras.z < -100000)		TGF.VTras.z = 100000;		if (TGF.VTras.z > 10000) TGF.VTras.z = 100000;
		TG.VTras.x = 0.0;				TG.VTras.y = 0.0;		TG.VTras.z = 0.0;
		break;

		// Tecla 0, INSERT
	case '0':
		// Acumular transformacions Geomètriques (variable TG) i de pan en variables fixes (variable TGF)
		TGF.VScal.x *= TG.VScal.x;		TGF.VScal.y *= TG.VScal.y; TGF.VScal.z *= TG.VScal.z;
		if (TGF.VScal.x > 8192.0) TGF.VScal.x = 8192.0;		if (TG.VScal.x < 0.125) TG.VScal.x = 0.125;
		if (TGF.VScal.y > 8192.0) TGF.VScal.y = 8192.0;		if (TG.VScal.y < 0.125) TG.VScal.y = 0.125;
		if (TGF.VScal.z > 8192.0) TGF.VScal.z = 8192.0;		if (TG.VScal.z < 0.125) TG.VScal.z = 0.125;
		TG.VScal.x = 1.0;				TG.VScal.y = 1.0;			TG.VScal.z = 1.0;
		TGF.VRota.x += TG.VRota.x;		TGF.VRota.y += TG.VRota.y;	TGF.VRota.z += TG.VRota.z;
		if (TGF.VRota.x >= 360.0) TGF.VRota.x -= 360.0; 	if (TGF.VRota.x < 0.0) TGF.VRota.x += 360.0;
		if (TGF.VRota.y >= 360.0) TGF.VRota.y -= 360.0;		if (TGF.VRota.y < 0.0) TGF.VRota.y += 360.0;
		if (TGF.VRota.z >= 360.0) TGF.VRota.z -= 360.0;		if (TGF.VRota.z < 0.0) TGF.VRota.z += 360.0;
		TG.VRota.x = 0.0;				TG.VRota.y = 0.0;			TG.VRota.z = 0.0;
		TGF.VTras.x += TG.VTras.x;		TGF.VTras.y += TG.VTras.y;	TGF.VTras.z += TG.VTras.z;
		if (TGF.VTras.x < -100000.0)	TGF.VTras.x = 100000.0;		if (TGF.VTras.x > 10000.0) TGF.VTras.x = 100000.0;
		if (TGF.VTras.y < -100000.0)	TGF.VTras.y = 100000.0;		if (TGF.VTras.y > 10000.0) TGF.VTras.y = 100000.0;
		if (TGF.VTras.z < -100000.0)	TGF.VTras.z = 100000.0;		if (TGF.VTras.z > 10000.0) TGF.VTras.z = 100000.0;
		TG.VTras.x = 0.0;				TG.VTras.y = 0.0;			TG.VTras.z = 0.0;
		break;

		// Tecla Delete: Esborrar les Transformacions Geomètriques Calculades
	case VK_DELETE:
		// Inicialitzar els valors de transformacions Geomètriques i de pan en variables fixes.
		TGF.VScal.x = 1.0;		TGF.VScal.y = 1.0;;		TGF.VScal.z = 1.0;
		TG.VScal.x = 1.0;		TG.VScal.y = 1.0;		TG.VScal.z = 1.0;
		TGF.VRota.x = 0.0;		TGF.VRota.y = 0.0;		TGF.VRota.z = 0.0;
		TG.VRota.x = 0.0;		TG.VRota.y = 0.0;		TG.VRota.z = 0.0;
		TGF.VTras.x = 0.0;		TGF.VTras.y = 0.0;		TGF.VTras.z = 0.0;
		TG.VTras.x = 0.0;		TG.VTras.y = 0.0;		TG.VTras.z = 0.0;
		break;

	default:
		if (pan) Teclat_Pan(nChar, nRepCnt);
		else if (camera == CAM_NAVEGA) Teclat_Navega(nChar, nRepCnt);
		else if (!sw_color) Teclat_ColorFons(nChar, nRepCnt);
		else Teclat_ColorObjecte(nChar, nRepCnt);
		break;
	}
}

// Teclat_TransRota: Teclat pels canvis del valor del vector de l'angle de rotació per X,Y,Z.
void CEntornVGIView::Teclat_TransRota(UINT nChar, UINT nRepCnt)
{
	switch (nChar)
	{
		// Tecla cursor amunt ('8') - NUMERIC KEYPAD
	case VK_NUMPAD8: // 104:
		TG.VRota.x += nRepCnt * fact_Rota;
		if (TG.VRota.x >= 360.0) TG.VRota.x -= 360.0;

		// Entorn VGI. QUATERNIONS: Definir nou angle rotació X com a quaternió (angleQ) i multiplicar-lo per qT --> qT=angleQ*qT. 
		if (rotaQ) {
			/*
						angle += nRepCnt * fact_Rota;
						while (angle >= 360.0f) angle -= 360.0f;
						EixAngleToQuat(1.0, 0.0, 0.0, angle, angleQ);
						QuatMul(angleQ, qT, qT);
						QuatToMatrix(qT, QMatrix);
			*/
		}
		break;

		// Tecla cursor amunt ('8')
	case '8':
		TG.VRota.x += nRepCnt * fact_Rota;
		if (TG.VRota.x >= 360.0) TG.VRota.x -= 360.0;

		// Entorn VGI. QUATERNIONS: Definir nou angle rotació X com a quaternió (angleQ) i multiplicar-lo per qT --> qT=angleQ*qT.
		if (rotaQ) {
			/*
						angle += nRepCnt * fact_Rota;
						while (angle >= 360.0f) angle -= 360.0f;
						EixAngleToQuat(1.0, 0.0, 0.0, angle, angleQ);
						QuatMul(angleQ, qT, qT);
						QuatToMatrix(qT, QMatrix);
			*/
		}
		break;

		// Tecla cursor avall ('2') - NUMERIC KEYPAD
	case VK_NUMPAD2: // 98:
		TG.VRota.x -= nRepCnt * fact_Rota;
		if (TG.VRota.x < 0.0) TG.VRota.x += 360.0;
		// Entorn VGI. QUATERNIONS: Definir nou angle rotació X com a quaternió (angleQ) i multiplicar-lo per qT --> qT=angleQ*qT.
		if (rotaQ) { 	// TO DO. PENDENT DE FER.

		}
		break;

		// Tecla cursor avall ('2') - NUMERIC KEYPAD
	case '2':
		TG.VRota.x -= nRepCnt * fact_Rota;
		if (TG.VRota.x < 0.0) TG.VRota.x += 360.0;
		// Entorn VGI. QUATERNIONS: Definir nou angle rotació X com a quaternió (angleQ) i multiplicar-lo per qT --> qT=angleQ*qT.
		if (rotaQ) { 	// TO DO. PENDENT DE FER.

		}
		break;

		// Tecla cursor esquerra ('4') - NUMERIC KEYPAD
	case VK_NUMPAD4: //100:
		TG.VRota.y -= nRepCnt * fact_Rota;
		if (TG.VRota.y < 0.0) TG.VRota.y += 360.0;
		// Entorn VGI. QUATERNIONS: Definir nou angle rotació X com a quaternió (angleQ) i multiplicar-lo per qT --> qT=angleQ*qT.
		if (rotaQ) {	// TO DO. PENDENT DE FER.

		}
		break;

		// Tecla cursor esquerra ('4')
	case '4':
		TG.VRota.y -= nRepCnt * fact_Rota;
		if (TG.VRota.y < 0.0) TG.VRota.y += 360.0;
		// Entorn VGI. QUATERNIONS: Definir nou angle rotació X com a quaternió (angleQ) i multiplicar-lo per qT --> qT=angleQ*qT.
		if (rotaQ) {	// TO DO. PENDENT DE FER.

		}
		break;

		// Tecla cursor dret ('6') - NUMERIC KEYPAD
	case VK_NUMPAD6: // 102:
		TG.VRota.y += nRepCnt * fact_Rota;
		if (TG.VRota.y >= 360.0) TG.VRota.y -= 360.0;
		// Entorn VGI. QUATERNIONS: Definir nou angle rotació X com a quaternió (angleQ) i multiplicar-lo per qT --> qT=angleQ*qT.
		if (rotaQ) {	// TO DO. PENDENT DE FER.

		}
		break;

		// Tecla cursor dret ('6')
	case '6':
		TG.VRota.y += nRepCnt * fact_Rota;
		if (TG.VRota.y >= 360.0) TG.VRota.y -= 360.0;
		// Entorn VGI. QUATERNIONS: Definir nou angle rotació X com a quaternió (angleQ) i multiplicar-lo per qT --> qT=angleQ*qT.
		if (rotaQ) { 	// TO DO. PENDENT DE FER.

		}
		break;

		// Tecla Return NUMERIC KEYPAD
	case VK_RETURN:
		TG.VRota.y += nRepCnt * fact_Rota;
		if (TG.VRota.y >= 360.0) TG.VRota.y -= 360.0;
		// Entorn VGI. QUATERNIONS: Definir nou angle rotació X com a quaternió (angleQ) i multiplicar-lo per qT --> qT=angleQ*qT.
		if (rotaQ) { 	// TO DO. PENDENT DE FER.

		}
		break;

		// Tecla HOME ('7') - NUMERIC KEYPAD
	case VK_NUMPAD7: //103:
		TG.VRota.z += nRepCnt * fact_Rota;
		if (TG.VRota.z >= 360.0) TG.VRota.z -= 360.0;
		// Entorn VGI. QUATERNIONS: Definir nou angle rotació X com a quaternió (angleQ) i multiplicar-lo per qT --> qT=angleQ*qT.
		if (rotaQ) { 	// TO DO. PENDENT DE FER.

		}
		break;

		// Tecla HOME ('7')
	case '7': //103:
		TG.VRota.z += nRepCnt * fact_Rota;
		if (TG.VRota.z >= 360.0) TG.VRota.z -= 360.0;
		// Entorn VGI. QUATERNIONS: Definir nou angle rotació X com a quaternió (angleQ) i multiplicar-lo per qT --> qT=angleQ*qT.
		if (rotaQ) { 	// TO DO. PENDENT DE FER.

		}
		break;

		// Tecla END ('1') - NUMERIC KEYPAD
	case VK_NUMPAD1: //97:
		TG.VRota.z -= nRepCnt * fact_Rota;
		if (TG.VRota.z < 0.0) TG.VRota.z += 360.0;
		// Entorn VGI. QUATERNIONS: Definir nou angle rotació X com a quaternió (angleQ) i multiplicar-lo per qT --> qT=angleQ*qT.
		if (rotaQ) { 	// TO DO. PENDENT DE FER.

		}
		break;

		// Tecla END ('1')
	case '1':
		TG.VRota.z -= nRepCnt * fact_Rota;
		if (TG.VRota.z < 0.0) TG.VRota.z += 360.0;
		// Entorn VGI. QUATERNIONS: Definir nou angle rotació X com a quaternió (angleQ) i multiplicar-lo per qT --> qT=angleQ*qT.
		if (rotaQ) { 	// TO DO. PENDENT DE FER.

		}
		break;

		// Tecla PgUp ('9') - NUMERIC KEYPAD
	case VK_NUMPAD9: // 105:
		fact_Rota /= 2.0;
		if (fact_Rota < 1.0) fact_Rota = 1.0;
		break;

		// Tecla PgUp
	case VK_PRIOR:
		fact_Rota /= 2.0;
		if (fact_Rota < 1.0) fact_Rota = 1.0;
		break;

		// Tecla PgUp ('9')
	case '9':
		fact_Rota /= 2.0;
		if (fact_Rota < 1.0) fact_Rota = 1.0;
		break;

		// Tecla PgDown ('3') - NUMERIC KEYPAD
	case VK_NUMPAD3: //99:
		fact_Rota *= 2;
		if (fact_Rota > 90.0) fact_Rota = 90.0;
		break;

		// Tecla PgDown ('3') - NUMERIC KEYPAD
	case VK_NEXT:
		fact_Rota *= 2;
		if (fact_Rota > 90.0) fact_Rota = 90.0;
		break;

		// Tecla PgDown ('3')
	case '3':
		fact_Rota *= 2;
		if (fact_Rota > 90.0) fact_Rota = 90.0;
		break;

		// Entorn VGI. QUATERNIONS: Tecla F5 (Activar animació cossos rígids per QUATERNIONS) -> PENDENT DE FER
	case VK_F5:
		if (rotaQ) { // TO DO. PENDENT DE FER

		}
		break;

		// Entorn VGI. QUATERNIONS: Tecla Pausa (Activar/parar animació cossos rígids per QUATERNIONS) -> PENDENT DE FER
	case VK_PAUSE:
		if (rotaQ) {	// TO DO. PENDENT DE FER

		}
		break;

		// Entorn VGI. QUATERNIONS: Tecla End (Para animació i inicialitzar vector Keyframes - PENDENT DE FER
	case VK_END:
		if (rotaQ) {	// TO DO. PENDENT DE FER

		}
		break;

		// Entorn VGI. QUATERNIONS:  Tecla F3 (Accelerar animació cossos rígids per QUATERNIONS) - PENDENT DE FER (ADDICIONAL)
	case VK_F3:
		if (rotaQ) {	// TO DO. PENDENT DE FER (ADDICIONAL)

		}
		break;

		// Entorn VGI. QUATERNIONS: Tecla F4 (Desaccelerar animació cossos rígids per QUATERNIONS) - PENDENT DE FER (ADDICIONAL)
	case VK_F4:
		if (rotaQ) {	// TO Do. PENDENT DE FER (ADDICIONAL)

		}
		break;

		// Tecla Insert: Acumular transformacions Geomètriques (variable TG) i de pan en variables fixes (variable TGF)
	case VK_INSERT:
		// Entorn VGI. QUATERNIONS: Fixar els Quaternions en els keyframes (animació cossos rígids per QUATERNIONS)
		if (rotaQ) { // TO DO. PENDENT DE FER

		}
		else {
			TGF.VScal.x *= TG.VScal.x;	TGF.VScal.y *= TG.VScal.y; TGF.VScal.z *= TG.VScal.z;
			if (TGF.VScal.x > 8192.0) TGF.VScal.x = 8192.0;		if (TG.VScal.x < 0.125) TG.VScal.x = 0.125;
			if (TGF.VScal.y > 8192.0) TGF.VScal.y = 8192.0;		if (TG.VScal.y < 0.125) TG.VScal.y = 0.125;
			if (TGF.VScal.z > 8192.0) TGF.VScal.z = 8192.0;		if (TG.VScal.z < 0.125) TG.VScal.z = 0.125;
			TG.VScal.x = 1.0;				TG.VScal.y = 1.0;			TG.VScal.z = 1.0;
			TGF.VRota.x += TG.VRota.x;	TGF.VRota.y += TG.VRota.y; TGF.VRota.z += TG.VRota.z;
			if (TGF.VRota.x >= 360) TGF.VRota.x -= 360; 	if (TGF.VRota.x < 0) TGF.VRota.x += 360;
			if (TGF.VRota.y >= 360) TGF.VRota.y -= 360;		if (TGF.VRota.y < 0) TGF.VRota.y += 360;
			if (TGF.VRota.z >= 360) TGF.VRota.z -= 360;		if (TGF.VRota.z < 0) TGF.VRota.z += 360;
			TG.VRota.x = 0.0;				TG.VRota.y = 0.0;					TG.VRota.z = 0.0;
			TGF.VTras.x += TG.VTras.x;	TGF.VTras.y += TG.VTras.y; TGF.VTras.z += TG.VTras.z;
			if (TGF.VTras.x < -100000) TGF.VTras.x = 100000;		if (TGF.VTras.x > 10000) TGF.VTras.x = 100000;
			if (TGF.VTras.y < -100000) TGF.VTras.y = 100000;		if (TGF.VTras.y > 10000) TGF.VTras.y = 100000;
			if (TGF.VTras.z < -100000) TGF.VTras.z = 100000;		if (TGF.VTras.z > 10000) TGF.VTras.z = 100000;
			TG.VTras.x = 0.0;		TG.VTras.y = 0.0;		TG.VTras.z = 0.0;
		}
		break;

		// Tecla 0 NUMERIC KEYPAD, Insert: Acumular transformacions Geomètriques (variable TG) i de pan en variables fixes (variable TGF)
	case VK_NUMPAD0:
		// Entorn VGI. QUATERNIONS: Fixar els Quaternions en els keyframes (animació cossos rígids per QUATERNIONS)
		if (rotaQ) { // TO DO. PENDENT DE FER

		}
		else {
			TGF.VScal.x *= TG.VScal.x;	TGF.VScal.y *= TG.VScal.y; TGF.VScal.z *= TG.VScal.z;
			if (TGF.VScal.x > 8192.0) TGF.VScal.x = 8192.0;		if (TG.VScal.x < 0.125) TG.VScal.x = 0.125;
			if (TGF.VScal.y > 8192.0) TGF.VScal.y = 8192.0;		if (TG.VScal.y < 0.125) TG.VScal.y = 0.125;
			if (TGF.VScal.z > 8192.0) TGF.VScal.z = 8192.0;		if (TG.VScal.z < 0.125) TG.VScal.z = 0.125;
			TG.VScal.x = 1.0;		TG.VScal.y = 1.0;			TG.VScal.z = 1.0;
			TGF.VRota.x += TG.VRota.x;	TGF.VRota.y += TG.VRota.y; TGF.VRota.z += TG.VRota.z;
			if (TGF.VRota.x >= 360) TGF.VRota.x -= 360; 	if (TGF.VRota.x < 0) TGF.VRota.x += 360;
			if (TGF.VRota.y >= 360) TGF.VRota.y -= 360;		if (TGF.VRota.y < 0) TGF.VRota.y += 360;
			if (TGF.VRota.z >= 360) TGF.VRota.z -= 360;		if (TGF.VRota.z < 0) TGF.VRota.z += 360;
			TG.VRota.x = 0.0;		TG.VRota.y = 0.0;			TG.VRota.z = 0.0;
			TGF.VTras.x += TG.VTras.x;	TGF.VTras.y += TG.VTras.y; TGF.VTras.z += TG.VTras.z;
			if (TGF.VTras.x < -100000) TGF.VTras.x = 100000;		if (TGF.VTras.x > 10000) TGF.VTras.x = 100000;
			if (TGF.VTras.y < -100000) TGF.VTras.y = 100000;		if (TGF.VTras.y > 10000) TGF.VTras.y = 100000;
			if (TGF.VTras.z < -100000) TGF.VTras.z = 100000;		if (TGF.VTras.z > 10000) TGF.VTras.z = 100000;
			TG.VTras.x = 0.0;		TG.VTras.y = 0.0;			TG.VTras.z = 0.0;
		}
		break;

		// Tecla Insert: Acumular transformacions Geomètriques (variable TG) i de pan en variables fixes (variable TGF)
	case '0':
		// Entorn VGI. QUATERNIONS: Fixar els Quaternions en els keyframes (animació cossos rígids per QUATERNIONS)
		if (rotaQ) { // TO DO. PENDENT DE FER

		}
		else {
			TGF.VScal.x *= TG.VScal.x;	TGF.VScal.y *= TG.VScal.y; TGF.VScal.z *= TG.VScal.z;
			if (TGF.VScal.x > 8192.0) TGF.VScal.x = 8192.0;		if (TG.VScal.x < 0.125) TG.VScal.x = 0.125;
			if (TGF.VScal.y > 8192.0) TGF.VScal.y = 8192.0;		if (TG.VScal.y < 0.125) TG.VScal.y = 0.125;
			if (TGF.VScal.z > 8192.0) TGF.VScal.z = 8192.0;		if (TG.VScal.z < 0.125) TG.VScal.z = 0.125;
			TG.VScal.x = 1.0;		TG.VScal.y = 1.0;			TG.VScal.z = 1.0;
			TGF.VRota.x += TG.VRota.x;	TGF.VRota.y += TG.VRota.y; TGF.VRota.z += TG.VRota.z;
			if (TGF.VRota.x >= 360.0) TGF.VRota.x -= 360.0; 	if (TGF.VRota.x < 0.0) TGF.VRota.x += 360.0;
			if (TGF.VRota.y >= 360.0) TGF.VRota.y -= 360.0;		if (TGF.VRota.y < 0.0) TGF.VRota.y += 360.0;
			if (TGF.VRota.z >= 360.0) TGF.VRota.z -= 360.0;		if (TGF.VRota.z < 0.0) TGF.VRota.z += 360.0;
			TG.VRota.x = 0.0;		TG.VRota.y = 0.0;			TG.VRota.z = 0.0;
			TGF.VTras.x += TG.VTras.x;	TGF.VTras.y += TG.VTras.y; TGF.VTras.z += TG.VTras.z;
			if (TGF.VTras.x < -100000.0) TGF.VTras.x = 100000.0;		if (TGF.VTras.x > 10000.0) TGF.VTras.x = 100000.0;
			if (TGF.VTras.y < -100000.0) TGF.VTras.y = 100000.0;		if (TGF.VTras.y > 10000.0) TGF.VTras.y = 100000.0;
			if (TGF.VTras.z < -100000.0) TGF.VTras.z = 100000.0;		if (TGF.VTras.z > 10000.0) TGF.VTras.z = 100000.0;
			TG.VTras.x = 0.0;		TG.VTras.y = 0.0;			TG.VTras.z = 0.0;
		}
		break;

		// Tecla Delete: Esborrar les Transformacions Geomètriques Calculades
	case VK_DELETE:
		// Inicialitzar els valors de transformacions Geomètriques i de pan en variables fixes.
		TGF.VScal.x = 1.0;	TGF.VScal.y = 1.0;;	TGF.VScal.z = 1.0;
		TG.VScal.x = 1.0;	TG.VScal.y = 1.0;	TG.VScal.z = 1.0;
		TGF.VRota.x = 0.0;	TGF.VRota.y = 0.0;	TGF.VRota.z = 0.0;
		TG.VRota.x = 0.0;	TG.VRota.y = 0.0;	TG.VRota.z = 0.0;
		TGF.VTras.x = 0.0;	TGF.VTras.y = 0.0;	TGF.VTras.z = 0.0;
		TG.VTras.x = 0.0;	TG.VTras.y = 0.0;	TG.VTras.z = 0.0;
		break;

		// Modificar vector d'Escalatge per teclat (actiu amb Rotació)
			// Tecla '+' (augmentar escalat)
	case VK_ADD: //107:
		if (escal) {
			TG.VScal.x = TG.VScal.x * 2.0;
			if (TG.VScal.x > 8192) TG.VScal.x = 8192.0;
			TG.VScal.y = TG.VScal.y * 2.0;
			if (TG.VScal.y > 8192) TG.VScal.y = 8192.0;
			TG.VScal.z = TG.VScal.z * 2.0;
			if (TG.VScal.z > 8192) TG.VScal.z = 8192.0;
		}
		break;

		// Modificar vector d'Escalatge per teclat (actiu amb Rotació)
			// Tecla '+' (augmentar escalat)
	case '+':
		if (escal) {
			TG.VScal.x = TG.VScal.x * 2.0;
			if (TG.VScal.x > 8192) TG.VScal.x = 8192.0;
			TG.VScal.y = TG.VScal.y * 2.0;
			if (TG.VScal.y > 8192) TG.VScal.y = 8192.0;
			TG.VScal.z = TG.VScal.z * 2;
			if (TG.VScal.z > 8192) TG.VScal.z = 8192.0;
		}
		break;

		// Tecla '-' (disminuir escalat)
	case VK_SUBTRACT: //109:
		if (escal) {
			TG.VScal.x = TG.VScal.x / 2.0;
			if (TG.VScal.x < 0.125) TG.VScal.x = 0.125;
			TG.VScal.y = TG.VScal.y / 2.0;
			if (TG.VScal.y < 0.125) TG.VScal.y = 0.125;
			TG.VScal.z = TG.VScal.z / 2.0;
			if (TG.VScal.z < 0.125) TG.VScal.z = 0.125;
		}
		break;

		// Tecla Espaiador
	case VK_SPACE:
		rota = !rota;
		trasl = !trasl;
		break;

	default:
		if (pan) Teclat_Pan(nChar, nRepCnt);
		else if (camera == CAM_NAVEGA) Teclat_Navega(nChar, nRepCnt);
		else if (!sw_color) Teclat_ColorFons(nChar, nRepCnt);
		else Teclat_ColorObjecte(nChar, nRepCnt);
		break;
	}
}


// Teclat_TransTraslada: Teclat pels canvis del valor de traslació per X,Y,Z.
void CEntornVGIView::Teclat_TransTraslada(UINT nChar, UINT nRepCnt)
{
	GLdouble vdir[3] = { 0, 0, 0 };
	double modul = 0;

	switch (nChar)
	{
		// Tecla cursor amunt ('8') - NUMERIC KEYPAD
	case VK_NUMPAD8: // 104:
		TG.VTras.x -= nRepCnt * fact_Tras;
		if (TG.VTras.x < -100000.0) TG.VTras.x = 100000.0;
		break;

		// Tecla cursor amunt ('8')
	case '8':
		TG.VTras.x -= nRepCnt * fact_Tras;
		if (TG.VTras.x < -100000.0) TG.VTras.x = 100000;
		break;

		// Tecla cursor avall ('2') - NUMERIC KEYPAD
	case VK_NUMPAD2: // 98:
		TG.VTras.x += nRepCnt * fact_Tras;
		if (TG.VTras.x > 10000.0) TG.VTras.x = 100000.0;
		break;

		// Tecla cursor avall ('2')
	case '2':
		TG.VTras.x += nRepCnt * fact_Tras;
		if (TG.VTras.x > 10000.0) TG.VTras.x = 100000.0;
		break;

		// Tecla cursor esquerra ('4') - NUMERIC KEYPAD
	case VK_NUMPAD4: // 100:
		TG.VTras.y -= nRepCnt * fact_Tras;
		if (TG.VTras.y < -100000.0) TG.VTras.y = -100000.0;
		break;

		// Tecla cursor esquerra ('4')
	case '4':
		TG.VTras.y -= nRepCnt * fact_Tras;
		if (TG.VTras.y < -100000.0) TG.VTras.y = -100000.0;
		break;

		// Tecla cursor dret ('6') - NUMERIC KEYPAD
	case VK_NUMPAD6: // 102:
		TG.VTras.y += nRepCnt * fact_Tras;
		if (TG.VTras.y > 100000.0) TG.VTras.y = 100000.0;
		break;

		// Tecla cursor dret ('6')
	case '6':
		TG.VTras.y += nRepCnt * fact_Tras;
		if (TG.VTras.y > 100000.0) TG.VTras.y = 100000.0;
		break;

		// Tecla HOME ('7') - NUMERIC KEYPAD
	case VK_NUMPAD7: //103:
		TG.VTras.z += nRepCnt * fact_Tras;
		if (TG.VTras.z > 100000.0) TG.VTras.z = 100000.0;
		break;

		// Tecla HOME ('7')
	case VK_HOME: // 103:
		TG.VTras.z += nRepCnt * fact_Tras;
		if (TG.VTras.z > 100000.0) TG.VTras.z = 100000.0;
		break;

		// Tecla HOME ('7')
	case '7':
		TG.VTras.z += nRepCnt * fact_Tras;
		if (TG.VTras.z > 100000.0) TG.VTras.z = 100000.0;
		break;

		// Tecla END ('1') - NUMERIC KEYPAD
	case VK_NUMPAD1: // 97:
		TG.VTras.z -= nRepCnt * fact_Tras;
		if (TG.VTras.z < -100000.0) TG.VTras.z = -100000.0;
		break;

		// Tecla END ('1')
	case '1':
		TG.VTras.z -= nRepCnt * fact_Tras;
		if (TG.VTras.z < -100000.0) TG.VTras.z = -100000.0;
		break;

		// Tecla PgUp ('9') - NUMERIC KEYPAD
	case VK_NUMPAD9: // 105:
		fact_Tras /= 2.0;
		if (fact_Tras < 1) fact_Tras = 1.0;
		break;

		// Tecla PgUp
	case VK_PRIOR:
		fact_Tras /= 2.0;
		if (fact_Tras < 1) fact_Tras = 1.0;
		break;

		// Tecla PgUp ('9')
	case '9':
		fact_Tras /= 2.0;
		if (fact_Tras < 1.0) fact_Tras = 1.0;
		break;

		// Tecla PgDown ('3') - NUMERIC KEYPAD
	case VK_NUMPAD3: //99:
		fact_Tras *= 2.0;
		if (fact_Tras > 100000.0) fact_Tras = 100000.0;
		break;

		// Tecla PgDown ('3')
	case VK_NEXT:
		fact_Tras *= 2;
		if (fact_Tras > 100000) fact_Tras = 100000;
		break;

		// Tecla PgDown ('3')
	case '3':
		fact_Tras *= 2;
		if (fact_Tras > 100000.0) fact_Tras = 100000.0;
		break;

		// Modificar vector d'Escalatge per teclat (actiu amb Traslació)
			// Tecla '+' (augmentar escalat)
	case VK_ADD: // 107:
		TG.VScal.x = TG.VScal.x * 2.0;
		if (TG.VScal.x > 8192.0) TG.VScal.x = 8192.0;
		TG.VScal.y = TG.VScal.y * 2.0;
		if (TG.VScal.y > 8192.0) TG.VScal.y = 8192.0;
		TG.VScal.z = TG.VScal.z * 2.0;
		if (TG.VScal.z > 8192.0) TG.VScal.z = 8192.0;
		break;

		// Modificar vector d'Escalatge per teclat (actiu amb Traslació)
			// Tecla '+' (augmentar escalat)
	case '+':
		TG.VScal.x = TG.VScal.x * 2.0;
		if (TG.VScal.x > 8192.0) TG.VScal.x = 8192.0;
		TG.VScal.y = TG.VScal.y * 2.0;
		if (TG.VScal.y > 8192.0) TG.VScal.y = 8192.0;
		TG.VScal.z = TG.VScal.z * 2.0;
		if (TG.VScal.z > 8192.0) TG.VScal.z = 8192.0;
		break;

		// Tecla '-' (disminuir escalat)
	case VK_SUBTRACT: // 109:
		TG.VScal.x = TG.VScal.x / 2.0;
		if (TG.VScal.x < 0.125) TG.VScal.x = 0.125;
		TG.VScal.y = TG.VScal.y / 2.0;
		if (TG.VScal.y < 0.125) TG.VScal.y = 0.125;
		TG.VScal.z = TG.VScal.z / 2.0;
		if (TG.VScal.z < 0.125) TG.VScal.z = 0.125;
		break;

		// Tecla INSERT
	case VK_INSERT:
		// Acumular transformacions Geomètriques (variable TG) i de pan en variables fixes (variable TGF)
		TGF.VScal.x *= TG.VScal.x;		TGF.VScal.y *= TG.VScal.y; TGF.VScal.z *= TG.VScal.z;
		if (TGF.VScal.x > 8192.0) TGF.VScal.x = 8192.0;		if (TG.VScal.x < 0.125) TG.VScal.x = 0.125;
		if (TGF.VScal.y > 8192.0) TGF.VScal.y = 8192.0;		if (TG.VScal.y < 0.125) TG.VScal.y = 0.125;
		if (TGF.VScal.z > 8192.0) TGF.VScal.z = 8192.0;		if (TG.VScal.z < 0.125) TG.VScal.z = 0.125;
		TG.VScal.x = 1.0;				TG.VScal.y = 1.0;			TG.VScal.z = 1.0;
		TGF.VRota.x += TG.VRota.x;		TGF.VRota.y += TG.VRota.y; TGF.VRota.z += TG.VRota.z;
		if (TGF.VRota.x >= 360.0) TGF.VRota.x -= 360.0; 	if (TGF.VRota.x < 0.0) TGF.VRota.x += 360.0;
		if (TGF.VRota.y >= 360.0) TGF.VRota.y -= 360.0;		if (TGF.VRota.y < 0.0) TGF.VRota.y += 360.0;
		if (TGF.VRota.z >= 360.0) TGF.VRota.z -= 360.0;		if (TGF.VRota.z < 0.0) TGF.VRota.z += 360.0;
		TG.VRota.x = 0.0;				TG.VRota.y = 0.0;			TG.VRota.z = 0.0;
		TGF.VTras.x += TG.VTras.x;		TGF.VTras.y += TG.VTras.y;	TGF.VTras.z += TG.VTras.z;
		if (TGF.VTras.x < -100000.0) TGF.VTras.x = 100000.0;		if (TGF.VTras.x > 10000.0) TGF.VTras.x = 100000.0;
		if (TGF.VTras.y < -100000.0) TGF.VTras.y = 100000.0;		if (TGF.VTras.y > 10000.0) TGF.VTras.y = 100000.0;
		if (TGF.VTras.z < -100000.0) TGF.VTras.z = 100000.0;		if (TGF.VTras.z > 10000.0) TGF.VTras.z = 100000.0;
		TG.VTras.x = 0.0;				TG.VTras.y = 0.0;			TG.VTras.z = 0.0;
		break;

		// Tecla 0 NUMERIC KEYPAD, INSERT
	case VK_NUMPAD0:
		// Acumular transformacions Geomètriques (variable TG) i de pan en variables fixes (variable TGF)
		TGF.VScal.x *= TG.VScal.x;	TGF.VScal.y *= TG.VScal.y; TGF.VScal.z *= TG.VScal.z;
		if (TGF.VScal.x > 8192.0) TGF.VScal.x = 8192.0;		if (TG.VScal.x < 0.125) TG.VScal.x = 0.125;
		if (TGF.VScal.y > 8192.0) TGF.VScal.y = 8192.0;		if (TG.VScal.y < 0.125) TG.VScal.y = 0.125;
		if (TGF.VScal.z > 8192.0) TGF.VScal.z = 8192.0;		if (TG.VScal.z < 0.125) TG.VScal.z = 0.125;
		TG.VScal.x = 1.0;			TG.VScal.y = 1.0;				TG.VScal.z = 1.0;
		TGF.VRota.x += TG.VRota.x;	TGF.VRota.y += TG.VRota.y; TGF.VRota.z += TG.VRota.z;
		if (TGF.VRota.x >= 360.0) TGF.VRota.x -= 360.0; 	if (TGF.VRota.x < 0.0) TGF.VRota.x += 360.0;
		if (TGF.VRota.y >= 360.0) TGF.VRota.y -= 360.0;		if (TGF.VRota.y < 0.0) TGF.VRota.y += 360.0;
		if (TGF.VRota.z >= 360.0) TGF.VRota.z -= 360.0;		if (TGF.VRota.z < 0.0) TGF.VRota.z += 360.0;
		TG.VRota.x = 0.0;			TG.VRota.y = 0.0;				TG.VRota.z = 0.0;
		TGF.VTras.x += TG.VTras.x;	TGF.VTras.y += TG.VTras.y; TGF.VTras.z += TG.VTras.z;
		if (TGF.VTras.x < -100000.0) TGF.VTras.x = 100000.0;		if (TGF.VTras.x > 10000.0) TGF.VTras.x = 100000.0;
		if (TGF.VTras.y < -100000.0) TGF.VTras.y = 100000.0;		if (TGF.VTras.y > 10000.0) TGF.VTras.y = 100000.0;
		if (TGF.VTras.z < -100000.0) TGF.VTras.z = 100000.0;		if (TGF.VTras.z > 10000.0) TGF.VTras.z = 100000.0;
		TG.VTras.x = 0.0;			TG.VTras.y = 0.0;				TG.VTras.z = 0.0;
		break;

		// Tecla 0, INSERT
	case '0':
		// Acumular transformacions Geomètriques (variable TG) i de pan en variables fixes (variable TGF)
		TGF.VScal.x *= TG.VScal.x;	TGF.VScal.y *= TG.VScal.y; TGF.VScal.z *= TG.VScal.z;
		if (TGF.VScal.x > 8192.0) TGF.VScal.x = 8192.0;		if (TG.VScal.x < 0.125) TG.VScal.x = 0.125;
		if (TGF.VScal.y > 8192.0) TGF.VScal.y = 8192.0;		if (TG.VScal.y < 0.125) TG.VScal.y = 0.125;
		if (TGF.VScal.z > 8192.0) TGF.VScal.z = 8192.0;		if (TG.VScal.z < 0.125) TG.VScal.z = 0.125;
		TG.VScal.x = 1.0;			TG.VScal.y = 1.0;			TG.VScal.z = 1.0;
		TGF.VRota.x += TG.VRota.x;	TGF.VRota.y += TG.VRota.y; TGF.VRota.z += TG.VRota.z;
		if (TGF.VRota.x >= 360.0) TGF.VRota.x -= 360.0; 	if (TGF.VRota.x < 0.0) TGF.VRota.x += 360.0;
		if (TGF.VRota.y >= 360.0) TGF.VRota.y -= 360.0;		if (TGF.VRota.y < 0.0) TGF.VRota.y += 360.0;
		if (TGF.VRota.z >= 360.0) TGF.VRota.z -= 360.0;		if (TGF.VRota.z < 0.0) TGF.VRota.z += 360.0;
		TG.VRota.x = 0.0;			TG.VRota.y = 0.0;			TG.VRota.z = 0.0;
		TGF.VTras.x += TG.VTras.x;	TGF.VTras.y += TG.VTras.y; TGF.VTras.z += TG.VTras.z;
		if (TGF.VTras.x < -100000.0) TGF.VTras.x = 100000.0;	if (TGF.VTras.x > 10000.0) TGF.VTras.x = 100000.0;
		if (TGF.VTras.y < -100000.0) TGF.VTras.y = 100000.0;	if (TGF.VTras.y > 10000.0) TGF.VTras.y = 100000.0;
		if (TGF.VTras.z < -100000.0) TGF.VTras.z = 100000.0;	if (TGF.VTras.z > 10000.0) TGF.VTras.z = 100000.0;
		TG.VTras.x = 0.0;			TG.VTras.y = 0.0;			TG.VTras.z = 0.0;
		break;

		// Tecla Delete: Esborrar les Transformacions Geomètriques Calculades
	case VK_DELETE:
		// Inicialitzar els valors de transformacions Geomètriques i de pan en variables fixes.
		TGF.VScal.x = 1.0;		TGF.VScal.y = 1.0;;		TGF.VScal.z = 1.0;
		TG.VScal.x = 1.0;		TG.VScal.y = 1.0;		TG.VScal.z = 1.0;
		TGF.VRota.x = 0.0;		TGF.VRota.y = 0.0;		TGF.VRota.z = 0.0;
		TG.VRota.x = 0.0;		TG.VRota.y = 0.0;		TG.VRota.z = 0.0;
		TGF.VTras.x = 0.0;		TGF.VTras.y = 0.0;		TGF.VTras.z = 0.0;
		TG.VTras.x = 0.0;		TG.VTras.y = 0.0;		TG.VTras.z = 0.0;
		break;

		// Tecla Espaiador
	case VK_SPACE:
		rota = !rota;
		trasl = !trasl;
		break;

	default:
		if (pan) Teclat_Pan(nChar, nRepCnt);
		else if (camera == CAM_NAVEGA) Teclat_Navega(nChar, nRepCnt);
		else if (!sw_color) Teclat_ColorFons(nChar, nRepCnt);
		else Teclat_ColorObjecte(nChar, nRepCnt);
		break;
	}
}


// Teclat_Grid: Teclat pels desplaçaments dels gridXY, gridXZ i gridYZ.
void CEntornVGIView::Teclat_Grid(UINT nChar, UINT nRepCnt)
{
	switch (nChar)
	{
		// Key Up cursor ('8') - NUMERIC KEYPAD
	case VK_NUMPAD8: // 104:
		hgrid.x -= nRepCnt * PAS_GRID;
		break;

		// Key Up cursor ('8')
	case '8':
		hgrid.x -= nRepCnt * PAS_GRID;
		break;

		// Key Down cursor ('2') - NUMERIC KEYPAD
	case VK_NUMPAD2: // 98:
		hgrid.x += nRepCnt * PAS_GRID;
		break;

		// Key Down cursor ('2') - NUMERIC KEYPAD
	case '2':
		hgrid.x += nRepCnt * PAS_GRID;
		break;

		// Key Left cursor ('4') - NUMERIC KEYPAD
	case VK_NUMPAD4: // 100:
		hgrid.y -= nRepCnt * PAS_GRID;
		break;

		// Key Left cursor ('4')
	case '4':
		hgrid.y -= nRepCnt * PAS_GRID;
		break;

		// Key Right cursor ('6') - NUMERIC KEYPAD
	case VK_NUMPAD6: // 102:
		hgrid.y += nRepCnt * PAS_GRID;
		break;

		// Key Right cursor ('6')
	case '6':
		hgrid.y += nRepCnt * PAS_GRID;
		break;

		// Key HOME ('7') - NUMERIC KEYPAD
	case VK_NUMPAD7: // 103:
		hgrid.z += nRepCnt * PAS_GRID;
		break;

		// Key HOME
	case VK_HOME:
		hgrid.z += nRepCnt * PAS_GRID;
		break;

		// Key HOME ('7')
	case '7':
		hgrid.z += nRepCnt * PAS_GRID;
		break;

		// Key END ('1') - NUMERIC KEYPAD
	case VK_NUMPAD1: // 97:
		hgrid.z -= nRepCnt * PAS_GRID;
		break;

		// Key END ('1') - NUMERIC KEYPAD
	case '1':
		hgrid.z -= nRepCnt * PAS_GRID;
		break;

		// Key grid ('G')
	case 'G':
		sw_grid = !sw_grid;
		break;

	default:
		break;
	}
}


// Teclat_PasCorbes: Teclat per incrementar-Decrementar el pas de dibuix de les corbes (pas_CS).
void CEntornVGIView::Teclat_PasCorbes(UINT nChar, UINT nRepCnt)
{
	// Entorn VGI: Activació el contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);

	switch (nChar)
	{
		// Tecla '+' (incrementar pas_CS)
	case 107:
		pas_CS = pas_CS * 2.0;
		if (pas_CS > 0.5) pas_CS = 0.5;
		if (objecte == C_BSPLINE) {
			deleteVAOList(CRV_BSPLINE);		//Eliminar VAO anterior.
			//Set_VAOList(CRV_BSPLINE, load_BSpline_Curve_VAO(npts_T, PC_t, pas_CS)); // Genera corba i la guarda a la posició CRV_BSPLINE.
			Set_VAOList(CRV_BSPLINE, load_BSpline_Curve_EBO(npts_T, PC_t, pas_CS)); // Genera corba i la guarda a la posició CRV_BSPLINE.
		}
		else if (objecte == C_BEZIER) {
			deleteVAOList(CRV_BEZIER);		//Eliminar VAO anterior.
			//Set_VAOList(CRV_BEZIER, load_Bezier_Curve_VAO(npts_T, PC_t, pas_CS, false)); // Genera corba i la guarda a la posició CRV_BEZIER.
			Set_VAOList(CRV_BEZIER, load_Bezier_Curve_EBO(npts_T, PC_t, pas_CS, false)); // Genera corba i la guarda a la posició CRV_BEZIER.
		}
		else if (objecte == C_LEMNISCATA) {
			deleteVAOList(CRV_LEMNISCATA3D);		//Eliminar VAO anterior.
			Set_VAOList(CRV_LEMNISCATA3D, load_Lemniscata3D_EBO(800, pas_CS * 20.0)); // Genera corba i la guarda a la posició CRV_LEMNISCATA3D.
		}
		else if (objecte == C_HERMITTE) {
			deleteVAOList(CRV_HERMITTE);		//Eliminar VAO anterior.
			//Set_VAOList(CRV_HERMITTE, load_Hermitte_Curve_VAO(npts_T, PC_t, pas_CS)); // Genera corba i la guarda a la posició CRV_HERMITTE.
			Set_VAOList(CRV_HERMITTE, load_Hermitte_Curve_EBO(npts_T, PC_t, pas_CS)); // Genera corba i la guarda a la posició CRV_HERMITTE.
		}
		else if (objecte == C_CATMULL_ROM) {
			deleteVAOList(CRV_CATMULL_ROM);		//Eliminar VAO anterior.
			//Set_VAOList(CRV_CATMULL_ROM, load_CatmullRom_Curve_VAO(npts_T, PC_t, pas_CS)); // Genera corba i la guarda a la posició CRV_CATMULL_ROM.
			Set_VAOList(CRV_CATMULL_ROM, load_CatmullRom_Curve_EBO(npts_T, PC_t, pas_CS)); // Genera corba i la guarda a la posició CRV_CATMULL_ROM.
		}
		break;

		// Tecla '-' (decrementar pas_CS)
	case 109:
		pas_CS = pas_CS / 2;
		if (pas_CS < 0.0125) pas_CS = 0.00625;
		if (objecte == C_BSPLINE) {
			deleteVAOList(CRV_BSPLINE);		//Eliminar VAO anterior.
			//Set_VAOList(CRV_BSPLINE, load_BSpline_Curve_VAO(npts_T, PC_t, pas_CS)); // Genera corba i la guarda a la posició CRV_BSPLINE.
			Set_VAOList(CRV_BSPLINE, load_BSpline_Curve_EBO(npts_T, PC_t, pas_CS)); // Genera corba i la guarda a la posició CRV_BSPLINE.
		}
		else if (objecte == C_BEZIER) {
			deleteVAOList(CRV_BEZIER);		//Eliminar VAO anterior.
			//Set_VAOList(CRV_BEZIER, load_Bezier_Curve_VAO(npts_T, PC_t, pas_CS, false)); // Genera corba i la guarda a la posició CRV_BEZIER.
			Set_VAOList(CRV_BEZIER, load_Bezier_Curve_EBO(npts_T, PC_t, pas_CS, false)); // Genera corba i la guarda a la posició CRV_BEZIER.
		}
		else if (objecte == C_LEMNISCATA) {
			deleteVAOList(CRV_LEMNISCATA3D);		//Eliminar VAO anterior.
			//Set_VAOList(CRV_LEMNISCATA3D, load_Lemniscata3D_VAO(800, pas_CS * 20.0)); // Genera corba i la guarda a la posició CRV_LEMNISCATA3D.
			Set_VAOList(CRV_LEMNISCATA3D, load_Lemniscata3D_EBO(800, pas_CS * 20.0)); // Genera corba i la guarda a la posició CRV_LEMNISCATA3D.	
		}
		else if (objecte == C_HERMITTE) {
			deleteVAOList(CRV_HERMITTE);		//Eliminar VAO anterior.
			//Set_VAOList(CRV_HERMITTE, load_Hermitte_Curve_VAO(npts_T, PC_t, pas_CS)); // Genera corba i la guarda a la posició CRV_HERMITTE.
			Set_VAOList(CRV_HERMITTE, load_Hermitte_Curve_EBO(npts_T, PC_t, pas_CS)); // Genera corba i la guarda a la posició CRV_HERMITTE.
		}
		else if (objecte == C_CATMULL_ROM) {
			deleteVAOList(CRV_CATMULL_ROM);		//Eliminar VAO anterior.
			//Set_VAOList(CRV_CATMULL_ROM, load_CatmullRom_Curve_VAO(npts_T, PC_t, pas_CS)); // Genera corba i la guarda a la posició CRV_CATMULL_ROM.
			Set_VAOList(CRV_CATMULL_ROM, load_CatmullRom_Curve_EBO(npts_T, PC_t, pas_CS)); // Genera corba i la guarda a la posició CRV_CATMULL_ROM.
		}
		break;

		// Tecla PgUp ('9') (incrementar pas_CS)
	case VK_PRIOR:
		pas_CS = pas_CS * 2.0;
		if (pas_CS > 0.5) pas_CS = 0.5;
		if (objecte == C_BSPLINE) {
			deleteVAOList(CRV_BSPLINE);		//Eliminar VAO anterior.
			//Set_VAOList(CRV_BSPLINE, load_BSpline_Curve_VAO(npts_T, PC_t, pas_CS)); // Genera corba i la guarda a la posició CRV_BSPLINE.
			Set_VAOList(CRV_BSPLINE, load_BSpline_Curve_EBO(npts_T, PC_t, pas_CS)); // Genera corba i la guarda a la posició CRV_BSPLINE.
		}
		else if (objecte == C_BEZIER) {
			deleteVAOList(CRV_BEZIER);		//Eliminar VAO anterior.
			//Set_VAOList(CRV_BEZIER, load_Bezier_Curve_VAO(npts_T, PC_t, pas_CS, false)); // Genera corba i la guarda a la posició CRV_BEZIER.
			Set_VAOList(CRV_BEZIER, load_Bezier_Curve_EBO(npts_T, PC_t, pas_CS, false)); // Genera corba i la guarda a la posició CRV_BEZIER.
		}
		else if (objecte == C_LEMNISCATA) {
			deleteVAOList(CRV_LEMNISCATA3D);		//Eliminar VAO anterior.
			//Set_VAOList(CRV_LEMNISCATA3D, load_Lemniscata3D_EBO(800, pas_CS * 20.0)); // Genera corba i la guarda a la posició CRV_LEMNISCATA3D.
			Set_VAOList(CRV_LEMNISCATA3D, load_Lemniscata3D_EBO(800, pas_CS * 20.0)); // Genera corba i la guarda a la posició CRV_LEMNISCATA3D.
		}
		else if (objecte == C_HERMITTE) {
			deleteVAOList(CRV_HERMITTE);		//Eliminar VAO anterior.
			//Set_VAOList(CRV_HERMITTE, load_Hermitte_Curve_VAO(npts_T, PC_t, pas_CS)); // Genera corba i la guarda a la posició CRV_HERMITTE.
			Set_VAOList(CRV_HERMITTE, load_Hermitte_Curve_EBO(npts_T, PC_t, pas_CS)); // Genera corba i la guarda a la posició CRV_HERMITTE.
		}
		else if (objecte == C_CATMULL_ROM) {
			deleteVAOList(CRV_CATMULL_ROM);		//Eliminar VAO anterior.
			//Set_VAOList(CRV_CATMULL_ROM, load_CatmullRom_Curve_VAO(npts_T, PC_t, pas_CS)); // Genera corba i la guarda a la posició CRV_CATMULL_ROM.
			Set_VAOList(CRV_CATMULL_ROM, load_CatmullRom_Curve_EBO(npts_T, PC_t, pas_CS)); // Genera corba i la guarda a la posició CRV_CATMULL_ROM.
		}
		break;

		// Tecla PgDown ('3') (decrementar pas_CS)
	case VK_NEXT:
		pas_CS = pas_CS / 2;
		if (pas_CS < 0.0125) pas_CS = 0.00625;
		if (objecte == C_BSPLINE) {
			deleteVAOList(CRV_BSPLINE);		//Eliminar VAO anterior.
			//Set_VAOList(CRV_BSPLINE, load_BSpline_Curve_VAO(npts_T, PC_t, pas_CS)); // Genera corba i la guarda a la posició CRV_BSPLINE.
			Set_VAOList(CRV_BSPLINE, load_BSpline_Curve_EBO(npts_T, PC_t, pas_CS)); // Genera corba i la guarda a la posició CRV_BSPLINE.
		}
		else if (objecte == C_BEZIER) {
			deleteVAOList(CRV_BEZIER);		//Eliminar VAO anterior.
			//Set_VAOList(CRV_BEZIER, load_Bezier_Curve_VAO(npts_T, PC_t, pas_CS, false)); // Genera corba i la guarda a la posició CRV_BEZIER.
			Set_VAOList(CRV_BEZIER, load_Bezier_Curve_EBO(npts_T, PC_t, pas_CS, false)); // Genera corba i la guarda a la posició CRV_BEZIER.
		}
		else if (objecte == C_LEMNISCATA) {
			deleteVAOList(CRV_LEMNISCATA3D);		//Eliminar VAO anterior.
			//Set_VAOList(CRV_LEMNISCATA3D, load_Lemniscata3D_VAO(800, pas_CS * 20.0)); // Genera corba i la guarda a la posició CRV_LEMNISCATA3D.
			Set_VAOList(CRV_LEMNISCATA3D, load_Lemniscata3D_EBO(800, pas_CS * 20.0)); // Genera corba i la guarda a la posició CRV_LEMNISCATA3D.
		}
		else if (objecte == C_HERMITTE) {
			deleteVAOList(CRV_HERMITTE);		//Eliminar VAO anterior.
			//Set_VAOList(CRV_HERMITTE, load_Hermitte_Curve_VAO(npts_T, PC_t, pas_CS)); // Genera corba i la guarda a la posició CRV_HERMITTE.
			Set_VAOList(CRV_HERMITTE, load_Hermitte_Curve_EBO(npts_T, PC_t, pas_CS)); // Genera corba i la guarda a la posició CRV_HERMITTE.
		}
		else if (objecte == C_CATMULL_ROM) {
			deleteVAOList(CRV_CATMULL_ROM);		//Eliminar VAO anterior.
			//Set_VAOList(CRV_CATMULL_ROM, load_CatmullRom_Curve_VAO(npts_T, PC_t, pas_CS)); // Genera corba i la guarda a la posició CRV_CATMULL_ROM.
			Set_VAOList(CRV_CATMULL_ROM, load_CatmullRom_Curve_EBO(npts_T, PC_t, pas_CS)); // Genera corba i la guarda a la posició CRV_CATMULL_ROM.
		}
		break;

	default:
		if (transf)
		{
			if (rota) Teclat_TransRota(nChar, nRepCnt);
			else if (trasl) Teclat_TransTraslada(nChar, nRepCnt);
			else if (escal) Teclat_TransEscala(nChar, nRepCnt);
		}
		else if (pan) Teclat_Pan(nChar, nRepCnt);
		else if (camera == CAM_NAVEGA) Teclat_Navega(nChar, nRepCnt);
		else if (!sw_color) Teclat_ColorFons(nChar, nRepCnt);
		else Teclat_ColorObjecte(nChar, nRepCnt);
		break;
	}

	// Entorn VGI: Desactivació del contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);
}



// EntornVGI. ROBOT: Teclat_RobotMA: Teclat pels moviment del Robot en Modus A.
void CEntornVGIView::Teclat_RobotMA(UINT nChar, UINT nRepCnt)
{

	// ---------------- ROBOT: MODUS A
	switch (nChar)
	{
		// Tecla cursor esquerra. BOTÓ Bh+: Moviment (+) braç eix Z. 
	case VK_LEFT:

		break;

		// Tecla cursor dret. BOTÓ Bh-: Moviment (-) braç eix Z.
	case VK_RIGHT:

		break;

		// Tecla cursor amunt. BOTÓ Bv-: Moviment (-) braç eix X.
	case VK_UP:

		break;

		// Tecla cursor avall. BOTÓ Bv+: Moviment (+) braç eix X.
	case VK_DOWN:

		break;

		// Tecla Inici. BOTÓ MT: Tancar mà. 
	case VK_NUMPAD7:

		break;

		// Tecla Inici. BOTÓ MT: Tancar mà. 
	case VK_HOME:

		break;

		// Tecla Inici. BOTÓ MT: Tancar mà. 
	case '7':

		break;

		// Tecla End. BOTÓ MT: Tancar mà.
	case VK_NUMPAD1:

		break;

		// Tecla End. BOTÓ MT: Tancar mà.
	case VK_END:

		break;

		// Tecla End. BOTÓ MT: Tancar mà.
	case '1':

		break;

		// Tecla PgUp
	case VK_NUMPAD9:

		break;

		// Tecla PgUp
	case VK_PRIOR:

		break;

		// Tecla PgUp
	case '9':

		break;

		// Tecla PgDown
	case VK_NUMPAD3:

		break;

		// Tecla PgDown
	case VK_NEXT:

		break;

		// Tecla PgDown
	case '3':

		break;

		// Tecla F1: Desaccelerar animació
	case VK_F1:

		break;

		// Tecla F2: Incrementar animació
	case VK_F2:

		break;

		// Tecla F3: 
	case VK_F3:

		break;

		// Tecla F4:
	case VK_F4:

		break;

		// Tecla espaiador. Canviar modus de teclar (A -> B o B -> A)
	case VK_SPACE:

		break;

		// Tecla Insert
	case VK_INSERT:

		break;

		// Tecla '-': Desaccelerar animació
	case 109:

		break;

		// Tecla '+': Incrementar animació
	case 107:

		break;

		// Tecla F5 (Activar animació)
	case VK_F5:

		break;

		// Tecla Pausa (Activar/parar animació)
	case VK_PAUSE:

		break;

		// Tecla Pausa (Activar/parar animació)
	case VK_F7:

		break;

	default:
		if (!sw_color) Teclat_ColorFons(nChar, nRepCnt);
		else Teclat_ColorObjecte(nChar, nRepCnt);
		break;
	}
}


// EntornVGI. ROBOT: Teclat_RobotMB: Teclat pels moviment del Robot en Modus B.
void CEntornVGIView::Teclat_RobotMB(UINT nChar, UINT nRepCnt)
{

	// -------------------- ROBOT: MODUS B
	switch (nChar)
	{
		// Tecla cursor esquerra. BOTÓ Mh+: Moviment (+) ma eix Z. 
	case VK_LEFT:

		break;

		// Tecla cursor dret. BOTÓ Mh-: Moviment (-) ma eix Z. 
	case VK_RIGHT:

		break;

		// Tecla cursor amunt. BOTÓ Mv-: Moviment (-) ma eix X.
	case VK_UP:

		break;

		// Tecla cursor avall. BOTÓ Mv+: Moviment (+) ma eix X.
	case VK_DOWN:

		break;

		// Tecla Inici. BOTÓ Mb+: Moviment (+) ma eix -Y.
	case VK_HOME:

		break;

		// Tecla End. BOTÓ Mb-: Moviment (-) ma eix -Y.
	case VK_END:

		break;

		// Tecla PgUp
	case VK_PRIOR:

		break;

		// Tecla PgDown
	case VK_NEXT:

		break;

		// Tecla F1: Desaccelerar animació
	case VK_F1:

		break;

		// Tecla F2: Incrementar animació
	case VK_F2:

		break;

		// Tecla F3: 
	case VK_F3:

		break;

		// Tecla F4:
	case VK_F4:

		break;

		// Tecla espaiador. Canviar modus de teclar (A -> B o B -> A)
	case VK_SPACE:

		break;

		// Tecla Insert
	case VK_INSERT:

		break;

		// Tecla '-': Desaccelerar animació
	case 109:

		break;

		// Tecla '+': Incrementar animació
	case 107:

		break;

		// Tecla F5 (Activar animació)
	case VK_F5:

		break;

		// Tecla Pausa (Activar/parar animació)
	case VK_PAUSE:

		break;

		// Tecla Pausa (Activar/parar animació)
	case VK_F7:

		break;

	default:
		if (!sw_color) Teclat_ColorFons(nChar, nRepCnt);
		else Teclat_ColorObjecte(nChar, nRepCnt);
		break;
	}
}


/*------------------------------------------------------------------------ - */
/*                           CONTROL DEL RATOLI                              */
/* ------------------------------------------------------------------------- */

// OnLButtonDown: Funció que es crida quan s'apreta el botó esquerra del mouse.
void CEntornVGIView::OnLButtonDown(UINT nFlags, CPoint point)
{
	if (objecte == BILLAR && modeJocActual == MODE_FUTBOL && !MenuActiu()) {
		SetFocus();
		if (m_menu.BotoPausa(point.x, point.y, w, h)) { OnKeyDown(VK_ESCAPE, 1, 0); return; }

		// VGI_FUTBOL_CLIC: projectem el clic a un raig 3D, en coordenades locals de la taula.
		if (!futbol.disponible()) return;
		if (w > 0 && h > 0) {
			const glm::vec4 vp(0.0f, 0.0f, (float)w, (float)h);
			const glm::mat4 mv = ViewMatrix * GTMatrix;
			const glm::vec3 a = glm::unProject(glm::vec3((float)point.x, (float)(h - point.y), 0.0f), mv, ProjectionMatrix, vp);
			const glm::vec3 b = glm::unProject(glm::vec3((float)point.x, (float)(h - point.y), 1.0f), mv, ProjectionMatrix, vp);
			const glm::vec3 d = glm::normalize(b - a);
			float millor = glm::length(b - a);
			int tocada = -1;
			for (int i = 0; i < 11; ++i) {
				// El jugador 3D es seleccionable tambe pel cap.
				for (int part = 0; part < (i == 0 ? 1 : 2); ++part) {
					const glm::vec3 centre(futbol.p[i].x, futbol.p[i].y, part == 0 ? 0.32f : 0.53f);
					const glm::vec3 dif = centre - a;
					const float t = glm::dot(dif, d);
					const float dist2 = glm::dot(dif, dif) - t * t;
					const float radi = part == 0 ? FutbolBillar::radi + 0.025f : 0.105f;
					if (t > 0.0f && dist2 <= radi * radi) {
						const float entrada = t - std::sqrt((std::max)(0.0f, radi * radi - dist2));
						if (entrada >= 0.0f && entrada < millor) { millor = entrada; tocada = i; }
					}
				}
			}
			if (tocada >= 0 && tocada != futbol.seleccio) {
				if (futbol.seleccionaFitxa(tocada)) {
					m_futbolFitxaSeleccionada = true;
					ultimPuntRatoli = point; ratoliInicialitzat = true;
					InvalidateRect(NULL, false);
				}
				return; // clicar rival o pilota no dispara
			}
		}
		if (m_futbolFitxaSeleccionada && futbol.comencaRatoli()) {
			puntIniciCarrega = point; ultimPuntRatoli = point; ratoliInicialitzat = true;
			SetCapture(); InvalidateRect(NULL, false);
		}
		return;
	}
	if (!MenuActiu() && objecte == BILLAR && m_menu.BotoPausa(point.x, point.y, w, h)) {
		OnKeyDown(VK_ESCAPE, 1, 0);
		return;
	}
	if (MenuActiu())
	{
		SetFocus();
		m_menu.RatoliPrem(point.x, point.y, w, h);
		return;
	}

	if (objecte == BILLAR && !modeCameraBillar)
	{
		SetFocus();
		if (partidaDosJugadors.blancaEnMa() && bolaBlancaActiva &&
			BolesAturadesBillar() && !animantTir &&
			(modeJocActual != MODE_CLASSIC || !m_carregantEspai) && MouBlancaAmbRatoli(point))
		{
			m_arrossegantBlanca = true;
			SetCapture();
			return;
		}
		// A click outside the placement line must not start a shot.
		if (modeJocActual == MODE_CLASSIC && partidaDosJugadors.blancaEnMa()) return;
		if (BolesAturadesBillar() && bolaBlancaActiva && !animantTir && !m_carregantEspai)
		{
			carregantTir = true;
			velocitatTacPunta = 0.0f;
			puntIniciCarrega = point;
			ultimPuntRatoli = point;
			ratoliInicialitzat = true;
			SetCapture();
			InvalidateRect(NULL, false);
		}
		return;
	}
	// TODO: Agregue aquí su código de controlador de mensajes o llame al valor predeterminado

	// Entorn VGI: Detectem en quina posició s'ha apretat el botó esquerra del
	//				mouse i ho guardem a la variable m_PosEAvall i activem flag m_ButoEAvall
	m_ButoEAvall = true;
	m_PosEAvall = point;
	m_EsfeEAvall = OPV;

	CView::OnLButtonDown(nFlags, point);
}


// OnLButtonUp: Funció que es crida quan deixem d'apretar el botó esquerra del mouse.
void CEntornVGIView::OnLButtonUp(UINT nFlags, CPoint point)
{
	if (objecte == BILLAR && modeJocActual == MODE_FUTBOL && !MenuActiu()) {
		if (futbol.ratoliCarrega) {
			const float dx = float(point.x - puntIniciCarrega.x), dy = float(point.y - puntIniciCarrega.y);
			futbol.forcaRatoli((std::sqrt(dx * dx + dy * dy) - 5.f) / (std::max)(90.f, float(h) * 0.32f));
			const bool movimentAbans = futbol.moviment;
			if (futbol.acabaRatoli() & 8)SoCopTac();
			if (!movimentAbans && futbol.moviment) m_futbolFitxaSeleccionada = false;
			if (::GetCapture() == m_hWnd)ReleaseCapture();
			ultimPuntRatoli = point; InvalidateRect(NULL, false);
		} return;
	}
	if (MenuActiu())
	{
		ExecutaAccioMenu(m_menu.RatoliSolta(point.x, point.y, w, h));
		InvalidateRect(NULL, false);
		return;
	}

	if (objecte == BILLAR && !modeCameraBillar)
	{
		if (m_arrossegantBlanca)
		{
			MouBlancaAmbRatoli(point);
			m_arrossegantBlanca = false;
			if (::GetCapture() == m_hWnd) ReleaseCapture();
			return;
		}
		if (carregantTir)
		{
			carregantTir = false;
			if (::GetCapture() == m_hWnd) ReleaseCapture();
			const float dx = static_cast<float>(point.x - puntIniciCarrega.x);
			const float dy = static_cast<float>(point.y - puntIniciCarrega.y);
			const float distanciaArrossegament = std::sqrt(dx * dx + dy * dy);
			const float arrossegamentUtil = (std::max)(0.0f, distanciaArrossegament - 8.0f);
			// 8 px de zona morta i 500 px utilitzables fins a la potencia maxima (2.5 unitats/s).
			// Es mesura la distancia 2D: el ratoli pot arrossegar-se amunt, avall
			// o en diagonal, i el moviment es reflecteix directament en el tac.
			velocitatTacPunta = (std::min)(3.5f, arrossegamentUtil * 0.006f);
			if (velocitatTacPunta > 0.01f)
				ComencaTirBillar();
			else
				InvalidateRect(NULL, false);
		}
		return;
	}
	// TODO: Agregue aquí su código de controlador de mensajes o llame al valor predeterminado
	// Entorn VGI: Desactivem flag m_ButoEAvall quan deixem d'apretar botó esquerra del mouse.
	m_ButoEAvall = false;

	// OPCIÓ VISTA-->SATÈLIT: Càlcul increment desplaçament del Punt de Vista
	if ((satelit) && (projeccio != ORTO))
	{	//m_EsfeIncEAvall.R = m_EsfeEAvall.R - OPV.R;
		if (camera == CAM_ESFERICA) {
			m_EsfeIncEAvall.alfa = 0.01f * (OPV.alfa - m_EsfeEAvall.alfa); //if (abs(m_EsfeIncEAvall.alfa)<0.01) { if ((m_EsfeIncEAvall.alfa)>0.0) m_EsfeIncEAvall.alfa = 0.01 else m_EsfeIncEAvall.alfa=0.01}
			m_EsfeIncEAvall.beta = 0.01f * (OPV.beta - m_EsfeEAvall.beta);
			if (abs(m_EsfeIncEAvall.beta) < 0.01) {
				if ((m_EsfeIncEAvall.beta) > 0.0) m_EsfeIncEAvall.beta = 0.01;
				else m_EsfeIncEAvall.beta = 0.01;
			}
		}
		else if (camera == CAM_GEODE) {
			m_EsfeIncEAvall.alfa = 0.01f * (OPV_G.alfa - m_EsfeEAvall.alfa); //if (abs(m_EsfeIncEAvall.alfa)<0.01) { if ((m_EsfeIncEAvall.alfa)>0.0) m_EsfeIncEAvall.alfa = 0.01 else m_EsfeIncEAvall.alfa=0.01}
			m_EsfeIncEAvall.beta = 0.01f * (OPV_G.beta - m_EsfeEAvall.beta);
			if (abs(m_EsfeIncEAvall.beta) < 0.01) {
				if ((m_EsfeIncEAvall.beta) > 0.0) m_EsfeIncEAvall.beta = 0.01;
				else m_EsfeIncEAvall.beta = 0.01;
			}
		}
		if ((m_EsfeIncEAvall.R == 0.0) && (m_EsfeIncEAvall.alfa == 0.0) && (m_EsfeIncEAvall.beta == 0.0)) KillTimer(WM_TIMER);
		else SetTimer(WM_TIMER, 10, NULL);
	}
	CView::OnLButtonUp(nFlags, point);
}


// OnRButtonDown: Funció que es crida quan s'apreta el botó dret del mouse.
void CEntornVGIView::OnRButtonDown(UINT nFlags, CPoint point)
{
	// TODO: Agregue aquí su código de controlador de mensajes o llame al valor predeterminado

	// Entorn VGI: Detectem en quina posició s'ha apretat el botó esquerra del
	//				mouse i ho guardem a la variable m_PosEAvall i activem flag m_ButoDAvall
	m_ButoDAvall = true;
	m_PosDAvall = point;

	CView::OnRButtonDown(nFlags, point);
}


// OnRButtonUp: Funció que es crida quan deixem d'apretar el botó dret del mouse.
void CEntornVGIView::OnRButtonUp(UINT /* nFlags */, CPoint point)
{
	// Entorn VGI: Desactivem flag m_ButoEAvall quan deixem d'apretar botó esquerra del mouse.
	m_ButoDAvall = false;

	//ClientToScreen(&point);
	//OnContextMenu(this, point);

	// Si fullscreen afegir menú per a restaurar Pantalla Normal en posició del cursor.
	if (fullscreen) {
		ClientToScreen(&point);
		if (ContextMenu->GetSubMenu(0)) {
			CMenu* pSubMenu = ContextMenu->GetSubMenu(0);

			//if (fullscreen)	pSubMenu->CheckMenuItem(ID_VISTA_FULLSCREEN, MF_CHECKED);
			//else pSubMenu->CheckMenuItem(ID_VISTA_FULLSCREEN, MF_UNCHECKED);
			pSubMenu->TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON,
				point.x, point.y, this);
		}
	}

}


// OnMouseMove: Funció que es crida quan es mou el mouse. La utilitzem per la 
//				  Visualització Interactiva amb les tecles del mouse apretades per 
//				  modificar els paràmetres de P.V. (R,angleh,anglev) segons els 
//				  moviments del mouse.
//      PARAMETRES: - nFlags: Flags que controlen si el botó es apretat o no.
//					- point: Estructura (x,y) que dóna la posició del mouse 
//							 (coord. pantalla) quan el botó s'ha apretat.
void CEntornVGIView::OnMouseMove(UINT nFlags, CPoint point)
{
	if (objecte == BILLAR && modeJocActual == MODE_FUTBOL && !MenuActiu()) {
		if (!ratoliInicialitzat) { ultimPuntRatoli = point; ratoliInicialitzat = true; }
		if (futbol.ratoliCarrega) {
			const float dx = float(point.x - puntIniciCarrega.x), dy = float(point.y - puntIniciCarrega.y);
			futbol.forcaRatoli((std::sqrt(dx * dx + dy * dy) - 5.f) / (std::max)(90.f, float(h) * 0.32f));
		}
		else if (m_futbolFitxaSeleccionada && futbol.disponible()) futbol.angle -= float(point.x - ultimPuntRatoli.x) * 0.009f;
		ultimPuntRatoli = point; InvalidateRect(NULL, false); return;
	}
	if (objecte == BILLAR && m_arrossegantBlanca)
	{
		MouBlancaAmbRatoli(point);
		return;
	}
	if (MenuActiu())
	{
		m_menu.RatoliMou(point.x, point.y, w, h);
		InvalidateRect(NULL, false);
		return;
	}

	if (objecte == BILLAR && !modeCameraBillar)
	{
		if (!ratoliInicialitzat)
		{
			ultimPuntRatoli = point;
			ratoliInicialitzat = true;
		}
		if (carregantTir)
		{
			const float dx = static_cast<float>(point.x - puntIniciCarrega.x);
			const float dy = static_cast<float>(point.y - puntIniciCarrega.y);
			const float distanciaArrossegament = std::sqrt(dx * dx + dy * dy);
			const float arrossegamentUtil = (std::max)(0.0f, distanciaArrossegament - 8.0f);
			// Mateix calcul que durant el moviment; maximitzat als 508 px totals (2.5 unitats/s).
			velocitatTacPunta = (std::min)(3.5f, arrossegamentUtil * 0.006f);
			InvalidateRect(NULL, false);
		}
		else if (BolesAturadesBillar() && !animantTir)
		{
			const int desplacamentX = point.x - ultimPuntRatoli.x;
			angleTac -= static_cast<float>(desplacamentX) * 0.009f;
			if (desplacamentX != 0) InvalidateRect(NULL, false);
		}
		ultimPuntRatoli = point;
		return;
	}
	// TODO: Agregue aquí su código de controlador de mensajes o llame al valor predeterminado
	double modul = 0;
	GLdouble vdir[3] = { 0.0, 0.0, 0.0 };

	// TODO: Add your message handler code here and/or call default
	if (m_ButoEAvall && mobil && projeccio != CAP)
	{	// Entorn VGI: Determinació dels angles (en graus) segons l'increment
		//				horitzontal i vertical de la posició del mouse per càmeres Esfèrica i Geode.
		CSize gir = m_PosEAvall - point;
		m_PosEAvall = point;
		if (camera == CAM_ESFERICA)
		{	// Càmera Esfèrica
			OPV.beta = OPV.beta - gir.cx / 2.0;
			OPV.alfa = OPV.alfa + gir.cy / 2.0;

			// Entorn VGI: Control per evitar el creixement desmesurat dels angles.
			while (OPV.alfa >= 360.0)	OPV.alfa = OPV.alfa - 360.0;
			while (OPV.alfa < 0.0)		OPV.alfa = OPV.alfa + 360.0;
			while (OPV.beta >= 360.0)	OPV.beta = OPV.beta - 360.0;
			while (OPV.beta < 0.0)		OPV.beta = OPV.beta + 360.0;
		}
		else { // Càmera Geode
			OPV_G.beta = OPV_G.beta + gir.cx / 2.0;
			OPV_G.alfa = OPV_G.alfa + gir.cy / 2.0;
			// Entorn VGI: Control per evitar el creixement desmesurat dels angles
			while (OPV_G.alfa >= 360.0)	OPV_G.alfa = OPV_G.alfa - 360.0;
			while (OPV_G.alfa < 0.0f)		OPV_G.alfa = OPV_G.alfa + 360.0;
			while (OPV_G.beta >= 360.0)		OPV_G.beta = OPV_G.beta - 360.0;
			while (OPV_G.beta < 0.0)		OPV_G.beta = OPV_G.beta + 360.0;
		}
		InvalidateRect(NULL, false);
	}
	else if (m_ButoEAvall && camera == CAM_NAVEGA && (projeccio != CAP && projeccio != ORTO)) // Opció Navegació
	{
		// Entorn VGI: Canviar orientació en opció de Navegació
		CSize girn = m_PosEAvall - point;
		angleZ = girn.cx / 2.0;
		// Entorn VGI: Control per evitar el creixement desmesurat dels angles.
		if (angleZ >= 360.0) angleZ = angleZ - 360.0;
		if (angleZ < 0.0)	angleZ = angleZ + 360.0;

		// Entorn VGI: Segons orientació dels eixos Polars (Vis_Polar)
		if (Vis_Polar == POLARZ)
		{ // (X,Y,Z)
			n[0] = n[0] - opvN.x;
			n[1] = n[1] - opvN.y;
			n[0] = n[0] * cos(angleZ * PI / 180.0) - n[1] * sin(angleZ * PI / 180.0);
			n[1] = n[0] * sin(angleZ * PI / 180.0) + n[1] * cos(angleZ * PI / 180.0);
			n[0] = n[0] + opvN.x;
			n[1] = n[1] + opvN.y;
		}
		else if (Vis_Polar == POLARY)
		{ //(X,Y,Z) --> (Z,X,Y)
			n[2] = n[2] - opvN.z;
			n[0] = n[0] - opvN.x;
			n[2] = n[2] * cos(angleZ * PI / 180.0) - n[0] * sin(angleZ * PI / 180.0);
			n[0] = n[2] * sin(angleZ * PI / 180.0) + n[0] * cos(angleZ * PI / 180.0);
			n[2] = n[2] + opvN.z;
			n[0] = n[0] + opvN.x;
		}
		else if (Vis_Polar == POLARX)
		{ //(X,Y,Z) --> (Y,Z,X)
			n[1] = n[1] - opvN.y;
			n[2] = n[2] - opvN.z;
			n[1] = n[1] * cos(angleZ * PI / 180.0) - n[2] * sin(angleZ * PI / 180.0);
			n[2] = n[1] * sin(angleZ * PI / 180.0) + n[2] * cos(angleZ * PI / 180.0);
			n[1] = n[1] + opvN.y;
			n[2] = n[2] + opvN.z;
		}

		m_PosEAvall = point;
		InvalidateRect(NULL, false);
	}

	// Entorn VGI: Transformació Geomètrica interactiva pels eixos X,Y boto esquerra del mouse.
	else {
		bool transE = transX || transY;
		if (m_ButoEAvall && transE && transf)
		{
			// Calcular increment
			CSize girT = m_PosEAvall - point;
			if (transX)
			{
				long int incrT = girT.cx;
				if (trasl)
				{
					TG.VTras.x += incrT * fact_Tras;
					if (TG.VTras.x < -100000.0) TG.VTras.x = 100000.0;
					if (TG.VTras.x > 100000.0) TG.VTras.x = 100000.0;
				}
				else if (rota)
				{
					TG.VRota.x += incrT * fact_Rota;
					while (TG.VRota.x >= 360.0) TG.VRota.x -= 360.0;
					while (TG.VRota.x < 0.0) TG.VRota.x += 360.0;
				}
				else if (escal)
				{
					if (incrT < 0) incrT = -1 / incrT;
					TG.VScal.x = TG.VScal.x * incrT;
					if (TG.VScal.x < 0.25) TG.VScal.x = 0.25;
					if (TG.VScal.x > 8192.0) TG.VScal.x = 8192;
				}
			}
			if (transY)
			{
				long int incrT = girT.cy;
				if (trasl)
				{
					TG.VTras.y += incrT * fact_Tras;
					if (TG.VTras.y < -100000.0) TG.VTras.y = 100000;
					if (TG.VTras.y > 100000.0) TG.VTras.y = 100000;
				}
				else if (rota)
				{
					TG.VRota.y += incrT * fact_Rota;
					while (TG.VRota.y >= 360.0) TG.VRota.y -= 360;
					while (TG.VRota.y < 0.0) TG.VRota.y += 360;
				}
				else if (escal)
				{
					if (incrT <= 0.0)
					{
						if (incrT >= -2) incrT = -2;
						incrT = 1 / Log2(-incrT);
					}
					else incrT = Log2(incrT);
					TG.VScal.y = TG.VScal.y * incrT;
					if (TG.VScal.y < 0.25) TG.VScal.y = 0.25;
					if (TG.VScal.y > 8192) TG.VScal.y = 8192.0;
				}
			}
			m_PosEAvall = point;
			InvalidateRect(NULL, false);
		}
	}

	// Entorn VGI: Determinació del desplaçament del pan segons l'increment
	//				vertical de la posició del mouse (tecla dreta apretada).
	if (m_ButoDAvall && pan && (projeccio != CAP && projeccio != ORTO))
	{
		CSize zoomincr = m_PosDAvall - point;
		long int incrx = zoomincr.cx;
		long int incry = zoomincr.cy;

		// Desplaçament pan vertical
		tr_cpv.y -= incry * fact_pan;
		if (tr_cpv.y > 100000.0) tr_cpv.y = 100000.0;
		else if (tr_cpv.y < -100000) tr_cpv.y = -100000.0;

		// Desplaçament pan horitzontal
		tr_cpv.x += incrx * fact_pan;
		if (tr_cpv.x > 100000.0) tr_cpv.x = 100000;
		else if (tr_cpv.x < -100000.0) tr_cpv.x = -100000;

		m_PosDAvall = point;
		InvalidateRect(NULL, false);
	}
	// Determinació del paràmetre R segons l'increment
	//   vertical de la posició del mouse (tecla dreta apretada)
		//else if (m_ButoDAvall && zzoom && (projeccio!=CAP && projeccio!=ORTO))
	else if (m_ButoDAvall && (zzoom || zzoomO) && (projeccio != CAP))
	{
		CSize zoomincr = m_PosDAvall - point;
		long int incr = zoomincr.cy / 1.0;
		if (camera == CAM_ESFERICA) {	// Càmera Esfèrica
			OPV.R = OPV.R + incr;
			if (OPV.R < 0.25) OPV.R = 0.25;
		}
		else { // Càmera Geode
			OPV_G.R = OPV_G.R + incr;
			if (OPV_G.R < 0.0) OPV_G.R = 0.0;
		}
		m_PosDAvall = point;
		InvalidateRect(NULL, false);
	}
	else if (m_ButoDAvall && camera == CAM_NAVEGA && (projeccio != CAP && projeccio != ORTO))
	{	// Avançar en opció de Navegació
		if (m_PosDAvall != point)
		{
			CSize zoomincr = m_PosDAvall - point;

			double incr = zoomincr.cy / 2;

			vdir[0] = n[0] - opvN.x;
			vdir[1] = n[1] - opvN.y;
			vdir[2] = n[2] - opvN.z;
			modul = sqrt(vdir[0] * vdir[0] + vdir[1] * vdir[1] + vdir[2] * vdir[2]);
			vdir[0] = vdir[0] / modul;
			vdir[1] = vdir[1] / modul;
			vdir[2] = vdir[2] / modul;

			// Entorn VGI: Segons orientació dels eixos Polars (Vis_Polar)
			if (Vis_Polar == POLARZ)
			{ // (X,Y,Z)
				opvN.x += incr * vdir[0];
				opvN.y += incr * vdir[1];
				n[0] += incr * vdir[0];
				n[1] += incr * vdir[1];
			}
			else if (Vis_Polar == POLARY)
			{ //(X,Y,Z) --> (Z,X,Y)
				opvN.z += incr * vdir[2];
				opvN.x += incr * vdir[0];
				n[2] += incr * vdir[2];
				n[0] += incr * vdir[0];
			}
			else if (Vis_Polar == POLARX)
			{ //(X,Y,Z) --> (Y,Z,X)
				opvN.y += incr * vdir[1];
				opvN.z += incr * vdir[2];
				n[1] += incr * vdir[1];
				n[2] += incr * vdir[2];
			}

			m_PosDAvall = point;
			InvalidateRect(NULL, false);
		}
	}

	// Entorn VGI: Transformació Geomètrica interactiva per l'eix Z amb boto dret del mouse.
	else if (m_ButoDAvall && transZ && transf)
	{
		// Calcular increment
		CSize girT = m_PosDAvall - point;
		long int incrT = girT.cy;
		if (trasl)
		{
			TG.VTras.z += incrT * fact_Tras;
			if (TG.VTras.z < -100000.0) TG.VTras.z = 100000.0;
			if (TG.VTras.z > 100000.0) TG.VTras.z = 100000.0;
		}
		else if (rota)
		{
			incrT = girT.cx;
			TG.VRota.z += incrT * fact_Rota;
			while (TG.VRota.z >= 360.0) TG.VRota.z -= 360.0;
			while (TG.VRota.z < 0) TG.VRota.z += 360.0;
		}
		else if (escal)
		{
			if (incrT <= 0.0) {
				if (incrT >= -2) incrT = -2;
				incrT = 1 / Log2(-incrT);
			}
			else incrT = Log2(incrT);
			TG.VScal.z = TG.VScal.z * incrT;
			if (TG.VScal.z < 0.25) TG.VScal.z = 0.25;
			if (TG.VScal.z > 8192.0) TG.VScal.z = 8192.0;
		}

		m_PosDAvall = point;
		InvalidateRect(NULL, false);
	}

	CView::OnMouseMove(nFlags, point);
}


// OnMouseWheel: Funció que es crida quan es mou el rodet del mouse. La utilitzem per la 
//				  Visualització Interactiva per modificar el paràmetre R de P.V. (R,angleh,anglev) 
//				  segons el moviment del rodet del mouse.
//      PARAMETRES: - nFlags: Flags que controlen si el botó es apretat o no.
//					- zDelta: Unitats de desplaçament del rodet del mouse.
//					- pt: Estructura (x,y) que dóna la posició del mouse 
//							 (coord. pantalla) quan el botó s'ha apretat.
BOOL CEntornVGIView::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
	// TODO: Agregue aquí su código de controlador de mensajes o llame al valor predeterminado
	double modul = 0;
	GLdouble vdir[3] = { 0.0, 0.0, 0.0 };

	// Funció de zoom quan està activada la funció pan o les T. Geomètriques
	if ((zzoom || zzoomO) || (transX) || (transY) || (transZ))
	{
		if (camera == CAM_ESFERICA)
		{	// Càmera Esfèrica
			OPV.R = OPV.R + zDelta / 4.0;
			if (OPV.R < 0.25) OPV.R = 0.25;
			InvalidateRect(NULL, false);
		}
		else if (camera == CAM_GEODE)
		{	// Càmera Geode
			OPV_G.R = OPV_G.R + zDelta / 4.0;
			if (OPV_G.R < 0.0) OPV_G.R = 0.0;
			InvalidateRect(NULL, false);
		}
	}
	else if (camera == CAM_NAVEGA)
	{
		vdir[0] = n[0] - opvN.x;
		vdir[1] = n[1] - opvN.y;
		vdir[2] = n[2] - opvN.z;
		modul = sqrt(vdir[0] * vdir[0] + vdir[1] * vdir[1] + vdir[2] * vdir[2]);
		vdir[0] = vdir[0] / modul;
		vdir[1] = vdir[1] / modul;
		vdir[2] = vdir[2] / modul;

		// Entorn VGI: Segons orientació dels eixos Polars (Vis_Polar)
		if (Vis_Polar == POLARZ)
		{ // (X,Y,Z)
			opvN.x += (zDelta / 4.0) * vdir[0];
			opvN.y += (zDelta / 4.0) * vdir[1];
			n[0] += (zDelta / 4.0) * vdir[0];
			n[1] += (zDelta / 4.0) * vdir[1];
		}
		else if (Vis_Polar == POLARY)
		{ //(X,Y,Z) --> (Z,X,Y)
			opvN.z += (zDelta / 4.0) * vdir[2];
			opvN.x += (zDelta / 4.0) * vdir[0];
			n[2] += (zDelta / 4.0) * vdir[2];
			n[0] += (zDelta / 4.0) * vdir[0];
		}
		else if (Vis_Polar == POLARX)
		{ //(X,Y,Z) --> (Y,Z,X)
			opvN.y += (zDelta / 4.0) * vdir[1];
			opvN.z += (zDelta / 4.0) * vdir[2];
			n[1] += (zDelta / 4.0) * vdir[1];
			n[2] += (zDelta / 4.0) * vdir[2];
		}
		InvalidateRect(NULL, false);
	}

	return CView::OnMouseWheel(nFlags, zDelta, pt);
}


/* ------------------------------------------------------------------------- */
/*					     TIMER (ANIMACIÓ)									 */
/* ------------------------------------------------------------------------- */
/* ------------------------------------------------------------------------- */
/*                 FISICA DEL BILLAR: MOVIMENT I COLISIONS                   */
/* ------------------------------------------------------------------------- */
bool CEntornVGIView::BolesAturadesBillar() const
{
	const float llindar = 0.010f * 0.010f;
	if (bolaBlancaActiva &&
		velocitatBolaBlancaX * velocitatBolaBlancaX +
		velocitatBolaBlancaY * velocitatBolaBlancaY > llindar)
		return false;
	for (int i = 0; i < 15; ++i)
		if (bolesColorActives[i] && glm::dot(velocitatBolesColor[i], velocitatBolesColor[i]) > llindar)
			return false;
	return true;
}

void CEntornVGIView::ComencaTirBillar()
{
	if (objecte != BILLAR || !bolaBlancaActiva || !BolesAturadesBillar() || animantTir || carregantTir ||
		velocitatTacPunta <= 0.01f || !partidaDosJugadors.potTirar())
		return;
	if (!partidaDosJugadors.iniciaTir()) return;
	animantTir = true;
	tirAplicat = false;
	tempsAnimacioTac = 0.0f;
	MostraEstatPartida(_T("Tir en curs"));
	InvalidateRect(NULL, false);
}

void CEntornVGIView::ReiniciaBolesBillar()
{
	espaiClassicBloquejat = true;
	m_tornarCameraTir = false;
	m_arrossegantBlanca = false;
	m_tempsAvisPartida = 0.0f;
	m_avisPartida.clear();
	m_primerTirBreakPendent = true;
	m_variacioAngularBreakActiva = false;
	ReiniciaEstatContactesBreak();
	// La bola blanca comenca alineada amb el centre del rack per fer el primer xoc.
	posicioBolaBlancaX = -3.0f;
	posicioBolaBlancaY = 0.0f;
	acumuladorFisicaBillar = 0.0f;
	velocitatBolaBlancaX = 0.0f;
	velocitatBolaBlancaY = 0.0f;
	rotacioBolaBlanca = glm::mat4(1.0f);
	bolaBlancaActiva = true;
	tempsBolaBlancaFora = 0.0f;
	m_skinBlanca.Reinicia();	// La skin torna a Idle

	// Disposicio triangular exacta: esfera de radi 0.2 escalada per 0.55.
	// Els centres de boles veines queden separats exactament un diametre.
	const int ordenRack[15] = {
		1,
		11, 3,
		5, 8, 12,
		6, 7, 13, 9,
		2, 14, 4, 15, 10
	};

	const float radiBola = 0.2f * 0.55f;
	const float diametre = 2.0f * radiBola;
	const float startX = 2.6f;
	const float startY = 0.0f;
	const float separacioFilesX = diametre * 0.8660254038f; // sqrt(3) / 2
	const float separacioBolesY = diametre;

	for (int i = 0; i < 15; ++i)
	{
		posicioBolesColor[i] = glm::vec2(0.0f, 0.0f);
		velocitatBolesColor[i] = glm::vec2(0.0f, 0.0f);
		rotacioBolesColor[i] = glm::mat4(1.0f);
		bolesColorActives[i] = true;
	}

	int index = 0;
	for (int fila = 0; fila < 5; ++fila)
	{
		const float posX = startX + fila * separacioFilesX;
		for (int b = 0; b <= fila; ++b)
		{
			const float posY = startY + (b - fila * 0.5f) * separacioBolesY;
			const int numBola = ordenRack[index++];
			const int indiceBola = numBola - 1;
			posicioBolesColor[indiceBola] = glm::vec2(posX, posY);
		}
	}

	alertaBandaDetectada = false;
	bool soBandaAquestPas = false;
	m_carregantEspai = false;
	m_tempsCarregaEspai = 0.0f;
	for (int i = 0; i < 16; ++i) m_tempsForat[i] = 0.0f;
	angleTac = 0.0f;
	velocitatTacPunta = 0.0f;
	tempsAnimacioTac = 0.0f;
	carregantTir = false;
	animantTir = false;
	tirAplicat = false;
	ratoliInicialitzat = false;
	if (modeJocActual == MODE_ESCACS) {
		partidaDosJugadors.reiniciaEscacs();
		bolesColorActives[7] = false;
		// VGI_ESCACS_FORMACIO_V513: coordenades de casella, no posicions arbitraries.
		// Ordre existent: peo, alfil, torre, cavall, dama, rei, peo.
		const float pas = PasCasellaEscacs(ObTaulaBillar != nullptr);
		const glm::vec2 caselles[7] = {
			{-2.0f,-2.0f}, {-3.0f,-1.0f}, {-5.0f,-2.0f},
			{-3.0f,1.0f}, {-5.0f,2.0f}, {-6.0f,0.0f}, {-2.0f,2.0f}
		};
		for (int i = 0; i < 7; ++i) {
			posicioBolesColor[i] = caselles[i] * pas;
			posicioBolesColor[i + 8] = -posicioBolesColor[i];
		}
		posicioBolaBlancaX = 0.0f;
		posicioBolaBlancaY = 0.0f;
	}
	else partidaDosJugadors.reinicia();
	passeigEscacs = false;
	MostraEstatPartida(_T("Nova partida"));
}

bool CEntornVGIView::MouBlancaAmbRatoli(CPoint point)
{
	if (!partidaDosJugadors.blancaEnMa() || !bolaBlancaActiva || w <= 0 || h <= 0)
		return false;

	const glm::vec4 viewport(0.0f, 0.0f, (float)w, (float)h);
	const glm::vec3 inici = glm::unProject(glm::vec3((float)point.x, (float)(h - point.y), 0.0f),
		ViewMatrix, ProjectionMatrix, viewport);
	const glm::vec3 final = glm::unProject(glm::vec3((float)point.x, (float)(h - point.y), 1.0f),
		ViewMatrix, ProjectionMatrix, viewport);
	const float diferenciaZ = final.z - inici.z;
	if (std::abs(diferenciaZ) < 0.00001f) return false;
	const float t = ((modeJocActual == MODE_CLASSIC ? 0.25f : 0.15f) - inici.z) / diferenciaZ;
	if (t < 0.0f || t > 1.0f) return false;
	const glm::vec3 punt = inici + t * (final - inici);

	float novaX = -3.0f;
	float novaY = 0.0f;
	if (modeJocActual == MODE_ESCACS)
	{
		const int jugador = partidaDosJugadors.jugadorActual();
		const float direccio = jugador == 2 ? -1.0f : 1.0f;
		const glm::vec2 rei = PosicioReiJugadorEscacs(jugador, posicioBolesColor,
			bolesColorActives, ObTaulaBillar != nullptr);
		// La blanca nomes es pot moure al passadis davant del rei propi,
		// cap al centre de la taula; mai al costat oposat ni damunt del rei.
		const float distanciaDavant = (punt.x - rei.x) * direccio;
		if (distanciaDavant < 0.45f ||
			distanciaDavant > DISTANCIA_MAXIMA_BLANCA_DAVANT_REI ||
			std::abs(punt.y - rei.y) > 0.55f)
			return false;
		novaX = rei.x + direccio * (std::max)(DISTANCIA_BLANCA_DAVANT_REI,
			(std::min)(DISTANCIA_MAXIMA_BLANCA_DAVANT_REI, distanciaDavant));
		novaY = rei.y;
	}
	else
	{
		// El billar classic conserva el seu carril original de col.locacio.
		if (std::abs(punt.x + 3.0f) > 0.85f) return false;
		const float limit = ObTaulaBillar != nullptr ? 2.04f : 2.20f;
		novaY = (std::max)(-limit, (std::min)(limit, punt.y));
	}
	if (!PotMoureBlanca(novaX, novaY)) return false;

	posicioBolaBlancaX = novaX;
	posicioBolaBlancaY = novaY;
	velocitatBolaBlancaX = 0.0f;
	velocitatBolaBlancaY = 0.0f;
	InvalidateRect(NULL, false);
	return true;
}

void CEntornVGIView::RecolocaBolaBlancaBillar()
{
	if (!partidaDosJugadors.blancaEnMa() || !BolesAturadesBillar()) return;
	// VGI: find a free position on the existing shot line first.
	if (modeJocActual == MODE_CLASSIC) {
		const float limit = ObTaulaBillar != nullptr ? 2.04f : 2.20f;
		const auto posa = [&](float x, float y) -> bool {
			if (!PotMoureBlanca(x, y)) return false;
			posicioBolaBlancaX = x; posicioBolaBlancaY = y;
			velocitatBolaBlancaX = 0.0f; velocitatBolaBlancaY = 0.0f;
			rotacioBolaBlanca = glm::mat4(1.0f);
			bolaBlancaActiva = true; tempsBolaBlancaFora = 0.0f;
			m_tempsForat[0] = 0.0f; velocitatTacPunta = 0.0f;
			m_skinBlanca.Reinicia();
			return true;
			};
		// If all of the line is obstructed, use the nearest free position behind it.
		for (int fila = 0; fila <= 12; ++fila) {
			const float x = -3.0f - fila * 0.10f;
			if (posa(x, 0.0f)) return;
			for (int i = 1; i <= 220; ++i) {
				const float y = i * 0.01f;
				if (y > limit) break;
				if (posa(x, y) || posa(x, -y)) return;
			}
		}
		return;
	}
	// Chess Billar: recol.locacio al costat correcte i davant del rei del
	// jugador que acaba de rebre el torn. La cerca nomes avanca en X,
	// cap al centre de la taula; no desplaca la blanca lateralment.
	const int jugador = partidaDosJugadors.jugadorActual();
	const float direccio = jugador == 2 ? -1.0f : 1.0f;
	const glm::vec2 rei = PosicioReiJugadorEscacs(jugador, posicioBolesColor,
		bolesColorActives, ObTaulaBillar != nullptr);
	for (float distancia = DISTANCIA_BLANCA_DAVANT_REI;
		distancia <= DISTANCIA_MAXIMA_BLANCA_DAVANT_REI + 0.001f;
		distancia += 0.05f)
	{
		const float x = rei.x + direccio * distancia;
		const float y = rei.y;
		if (!PotMoureBlanca(x, y)) continue;
		posicioBolaBlancaX = x;
		posicioBolaBlancaY = y;
		velocitatBolaBlancaX = 0.0f;
		velocitatBolaBlancaY = 0.0f;
		rotacioBolaBlanca = glm::mat4(1.0f);
		bolaBlancaActiva = true;
		tempsBolaBlancaFora = 0.0f;
		m_tempsForat[0] = 0.0f; // La blanca ja torna a estar sobre la taula.
		velocitatTacPunta = 0.0f;
		m_skinBlanca.Reinicia();	// La skin torna a Idle
		return;
	}
}

bool CEntornVGIView::PotMoureBlanca(float x, float y) const
{
	if (x < (ObTaulaBillar != nullptr ? -4.20f : -4.70f) ||
		x >(ObTaulaBillar != nullptr ? 4.20f : 4.70f) ||
		y < (ObTaulaBillar != nullptr ? -2.04f : -2.20f) ||
		y >(ObTaulaBillar != nullptr ? 2.04f : 2.20f))
		return false;
	const glm::vec2 candidat(x, y);
	const bool blender = ObTaulaBillar != nullptr;
	const glm::vec2 forats[6] = {
		glm::vec2(blender ? -4.312f : -4.72f, blender ? 2.156f : 2.22f),
		glm::vec2(0.0f, blender ? 2.252f : 2.34f),
		glm::vec2(blender ? 4.312f : 4.72f, blender ? 2.156f : 2.22f),
		glm::vec2(blender ? -4.312f : -4.72f, blender ? -2.156f : -2.22f),
		glm::vec2(0.0f, blender ? -2.252f : -2.34f),
		glm::vec2(blender ? 4.312f : 4.72f, blender ? -2.156f : -2.22f)
	};
	for (const auto& forat : forats)
		if (glm::length(candidat - forat) < 0.40f) return false;
	for (int i = 0; i < 15; ++i)
	{
		if (!bolesColorActives[i]) continue;
		if (glm::length(candidat - posicioBolesColor[i]) < 0.222f) return false;
	}
	return true;
}

void CEntornVGIView::MostraEstatPartida(const CString& nota)
{
	// Durant la pantalla inicial no modifiquem el titol del document MDI.
	if (m_enMenu) return;
	CFrameWnd* marc = GetParentFrame();
	if (!marc) return;
	auto nomGrup = [](int grup) -> CString {
		if (grup == 1) return _T("Llises");
		if (grup == 2) return _T("Ratllades");
		return _T("Sense assignar");
		};
	const CString grup1 = nomGrup(partidaDosJugadors.grupJugador(1));
	const CString grup2 = nomGrup(partidaDosJugadors.grupJugador(2));
	CString estat;
	if (partidaDosJugadors.guanyador() != 0)
		estat.Format(_T("BILLAR 3D | HA GUANYAT EL JUGADOR %d | R: nova partida"), partidaDosJugadors.guanyador());
	else
		estat.Format(_T("BILLAR | TORN J%d%s | J1: %s (%d) | J2: %s (%d)"),
			partidaDosJugadors.jugadorActual(),
			partidaDosJugadors.blancaEnMa() ? _T(" - BLANCA EN MA") : _T(""),
			(LPCTSTR)grup1, partidaDosJugadors.bolesRestants(1),
			(LPCTSTR)grup2, partidaDosJugadors.bolesRestants(2));
	if (!nota.IsEmpty()) estat += _T(" | ") + nota;
	marc->SetWindowText(estat);
	marc->SetMessageText(estat);
}

void CEntornVGIView::ReiniciaEstatContactesBreak()
{
	for (int i = 0; i < 16; ++i)
		for (int j = 0; j < 16; ++j)
			m_estatContacteBreak[i][j] = 0;
}

void CEntornVGIView::FinalitzaPrimerTirBreak()
{
	m_variacioAngularBreakActiva = false;
	m_primerTirBreakPendent = false;
	ReiniciaEstatContactesBreak();
}

float CEntornVGIView::GeneraAngleAleatoriBreak()
{
	// El valor retornat ja esta en radians i correspon a [-25, +25] graus.
	std::uniform_real_distribution<float> distribucioGraus(-25.0f, 25.0f);
	return distribucioGraus(m_generadorAngularBreak) * 0.01745329251994329577f;
}

void CEntornVGIView::ActualitzaFisicaBillar(float deltaTemps)
{
	if (BolesAturadesBillar())
	{
		velocitatBolaBlancaX = 0.0f;
		velocitatBolaBlancaY = 0.0f;
		for (int i = 0; i < 15; ++i)
			velocitatBolesColor[i] = glm::vec2(0.0f, 0.0f);
		if (m_variacioAngularBreakActiva)
			FinalitzaPrimerTirBreak();
		return;
	}

	// Geometria coherent amb el dibuix: esfera GLUT de radi 0.2, escala 0.55.
	const float radi = 0.11f;
	const float diametre = 2.0f * radi;

	// Limits interiors dels coixins: x = +/-4.84 i y = +/-2.34.
	const float limitX = (ObTaulaBillar != nullptr ? 4.312f : 4.84f) - radi;
	const float limitY = (ObTaulaBillar != nullptr ? 2.156f : 2.34f) - radi;

	// Coeficients fisics. El fregament de rodolament s'expressa com a
	// desacceleracio (unitats de taula/s^2), independent dels FPS.
	// Amb el tir minim v0=2.25 i a=0.40, la blanca recorre els 5.38
	// unitats fins al rack i hi arriba a uns 0.87 unitats/s: contacte suau.
	const float desacceleracioRodolament = modeJocActual == MODE_CLASSIC ? 0.34f : 0.62f;
	const float restitucioBoles = modeJocActual == MODE_CLASSIC ? 0.94f : 0.86f;
	const float restitucioBanda = modeJocActual == MODE_CLASSIC ? 0.88f : 0.74f;
	const float fregamentTangencialBanda = modeJocActual == MODE_CLASSIC ? 0.985f : 0.93f;
	// VGI_ESCACS_PERFILS_V4: classic conserva els seus valors originals.
	const bool fisicaEscacs = modeJocActual != MODE_CLASSIC;
	const auto massaPeca = [&](int i) { return fisicaEscacs ? EscacsFisica::perfil(i).massa : 0.170f; };
	const float velocitatMinima = 0.010f;
	const float radiCapturaTronera = modeJocActual == MODE_CLASSIC ? 0.30f : 0.29f; // VGI_POCKET_FIX_V3
	const float margeContacte = 0.0015f;
	const float velocitatImpacteMinima = 0.0005f;

	// Centres de les sis troneres del model de l'escena.
	const glm::vec2 troneresProcedurals[6] = {
		glm::vec2(-4.72f,  2.22f), glm::vec2(0.0f,  2.34f), glm::vec2(4.72f,  2.22f),
		glm::vec2(-4.72f, -2.22f), glm::vec2(0.0f, -2.34f), glm::vec2(4.72f, -2.22f)
	};
	const glm::vec2 troneresBlender[6] = {
		glm::vec2(-4.312f,  2.156f), glm::vec2(0.0f,  2.252f), glm::vec2(4.312f,  2.156f),
		glm::vec2(-4.312f, -2.156f), glm::vec2(0.0f, -2.252f), glm::vec2(4.312f, -2.156f)
	};
	const glm::vec2* troneres = ObTaulaBillar != nullptr ? troneresBlender : troneresProcedurals;

	glm::vec2 posicions[16];
	glm::vec2 velocitats[16];
	bool actives[16];

	posicions[0] = glm::vec2(posicioBolaBlancaX, posicioBolaBlancaY);
	velocitats[0] = glm::vec2(velocitatBolaBlancaX, velocitatBolaBlancaY);
	actives[0] = bolaBlancaActiva;
	for (int i = 1; i < 16; ++i)
	{
		posicions[i] = posicioBolesColor[i - 1];
		velocitats[i] = velocitatBolesColor[i - 1];
		actives[i] = bolesColorActives[i - 1];
	}

	alertaBandaDetectada = false;
	bool soBandaAquestPas = false;
	// 1. Integracio exacta del moviment amb fregament de rodolament constant.
	// La distancia s'integra fins i tot quan una bola s'atura dins del pas.
	for (int i = 0; i < 16; ++i)
	{
		if (!actives[i]) continue;

		const float rapidesaInicial = glm::length(velocitats[i]);
		if (rapidesaInicial > 0.0f)
		{
			const glm::vec2 direccio = velocitats[i] / rapidesaInicial;
			const auto pas = FisicaBillarComuna::integra(rapidesaInicial, deltaTemps, fisicaEscacs ? EscacsFisica::perfil(i).fregament : desacceleracioRodolament);
			const float distancia = pas.distancia;
			const glm::vec2 desplacament = direccio * distancia;
			posicions[i] += desplacament;

			const float angleGir = distancia / radi;
			if (distancia > 0.000001f)
			{
				// Per rodolament sense lliscament, omega = ( -vy, vx, 0 ) / radi.
				// El signe s'inverteix automaticament quan canvia la direccio.
				const glm::vec3 eixGir = glm::vec3(-direccio.y, direccio.x, 0.0f);
				if (i == 0)
					rotacioBolaBlanca = glm::rotate(glm::mat4(1.0f), angleGir, eixGir) * rotacioBolaBlanca;
				else
					rotacioBolesColor[i - 1] = glm::rotate(glm::mat4(1.0f), angleGir, eixGir) * rotacioBolesColor[i - 1];
			}

			const float rapidesaFinal = pas.velocitatFinal;
			velocitats[i] = (rapidesaFinal < velocitatMinima)
				? glm::vec2(0.0f, 0.0f)
				: direccio * rapidesaFinal;
		}

		// Les troneres es comproven abans dels coixins per no fer rebotar
		// una bola que ja ha entrat a una tronera.
		int indexTronera = -1;
		for (int t = 0; t < 6; ++t)
		{
			if (glm::length(posicions[i] - troneres[t]) <= radiCapturaTronera)
			{
				indexTronera = t;
				break;
			}
		}
		if (indexTronera >= 0 && fisicaEscacs && EscacsFisica::reiProtegit(i, actives))
		{
			// Escut: la tronera actua com una banda circular; no afegim energia.
			const glm::vec2 forat = troneres[indexTronera];
			const glm::vec2 endins = glm::normalize(-forat);
			posicions[i] = forat + endins * (radiCapturaTronera + 0.015f);
			posicions[i].x = (std::max)(-limitX, (std::min)(limitX, posicions[i].x));
			posicions[i].y = (std::max)(-limitY, (std::min)(limitY, posicions[i].y));
			const float vn = glm::dot(velocitats[i], endins);
			if (vn < 0.0f) velocitats[i] -= (1.0f + restitucioBanda) * vn * endins;
			m_avisPartida = L"REI PROTEGIT: CAPTURA DUES PECES DEL SEU EQUIP";
			m_tempsAvisPartida = 1.6f;
			m_avisEsFalta = false;
			partidaDosJugadors.registraBanda();
			if (!soBandaAquestPas) { SoXocBanda(); soBandaAquestPas = true; }
			indexTronera = -1;
		}
		if (indexTronera >= 0)
		{
			SoBolaForat();
			m_tempsForat[i] = 0.42f;
			m_entradaForat[i] = posicions[i];
			m_centreForat[i] = troneres[indexTronera];
			m_avisPartida = i == 0 ? L"BOLA BLANCA EMBOCADA!" : L"BOLA " + std::to_wstring(i) + L" EMBOCADA!";
			if (modeJocActual == MODE_ESCACS && i != 0 && i != 8) {
				const wchar_t* noms[] = { L"PEO",L"ALFIL",L"TORRE",L"CAVALL",L"DAMA",L"REI",L"PEO" };
				const int tipus = i <= 7 ? i - 1 : i - 9;
				m_avisPartida = std::wstring(L"CAPTURA: ") + noms[tipus];
			}
			m_tempsAvisPartida = 1.6f;
			m_avisEsFalta = i == 0;
			partidaDosJugadors.registraEmbocada(i, indexTronera);
			actives[i] = false;
			velocitats[i] = glm::vec2(0.0f, 0.0f);
			continue;
		}

		// Coixins: es corregeix la posicio i nomes es reflecteix la component
		// normal que apunta cap a fora. La component tangent perd molt poca energia.
		if (posicions[i].x < -limitX)
		{
			posicions[i].x = -limitX;
			if (velocitats[i].x < 0.0f)
			{
				if (!soBandaAquestPas)
				{
					SoXocBanda();
					soBandaAquestPas = true;
				}

				velocitats[i].x = -velocitats[i].x * (fisicaEscacs ? EscacsFisica::perfil(i).rebotBanda : restitucioBanda);
				velocitats[i].y *= fregamentTangencialBanda;
			}
			alertaBandaDetectada = true;
			partidaDosJugadors.registraBanda();
		}
		else if (posicions[i].x > limitX)
		{
			posicions[i].x = limitX;
			if (velocitats[i].x > 0.0f)
			{
				if (!soBandaAquestPas)
				{
					SoXocBanda();
					soBandaAquestPas = true;
				}

				velocitats[i].x = -velocitats[i].x * (fisicaEscacs ? EscacsFisica::perfil(i).rebotBanda : restitucioBanda);
				velocitats[i].y *= fregamentTangencialBanda;
			}
			alertaBandaDetectada = true;
			partidaDosJugadors.registraBanda();
		}

		if (posicions[i].y < -limitY)
		{
			posicions[i].y = -limitY;
			if (velocitats[i].y < 0.0f)
			{
				if (!soBandaAquestPas)
				{
					SoXocBanda();
					soBandaAquestPas = true;
				}

				velocitats[i].y = -velocitats[i].y * (fisicaEscacs ? EscacsFisica::perfil(i).rebotBanda : restitucioBanda);
				velocitats[i].x *= fregamentTangencialBanda;
			}
			alertaBandaDetectada = true;
			partidaDosJugadors.registraBanda();
		}
		else if (posicions[i].y > limitY)
		{
			posicions[i].y = limitY;
			if (velocitats[i].y > 0.0f)
			{
				if (!soBandaAquestPas)
				{
					SoXocBanda();
					soBandaAquestPas = true;
				}

				velocitats[i].y = -velocitats[i].y * (fisicaEscacs ? EscacsFisica::perfil(i).rebotBanda : restitucioBanda);
				velocitats[i].x *= fregamentTangencialBanda;
			}
			alertaBandaDetectada = true;
			partidaDosJugadors.registraBanda();
		}
	}

	// 2. Generacio d'un contacte per parella. El petit marge inclou parelles
	// tangents (sense penetracio), imprescindible per transmetre el xoc al rack.
	// Com a maxim hi ha 16*15/2 = 120 contactes.
	struct ContacteBola
	{
		int a;
		int b;
		glm::vec2 normal;
		float impulsAcumulat;
		float velocitatObjectiu;
		bool contacteRegistrat;
	};
	ContacteBola contactes[120];
	int nombreContactes = 0;
	bool contactesColorAquestPas[16][16] = {};

	for (int i = 0; i < 16; ++i)
	{
		if (!actives[i]) continue;
		for (int j = i + 1; j < 16; ++j)
		{
			if (!actives[j]) continue;

			const glm::vec2 diferencia = posicions[j] - posicions[i];
			const float distancia2 = glm::dot(diferencia, diferencia);
			const float distanciaMaxima = diametre + margeContacte;
			if (distancia2 > distanciaMaxima * distanciaMaxima) continue;

			// La blanca te index 0 i queda expressament exclosa d'aquesta variacio.
			if (i > 0 && j > 0)
				contactesColorAquestPas[i][j] = true;

			const float distancia = std::sqrt((std::max)(distancia2, 0.0000000001f));
			const glm::vec2 normal = (distancia2 > 0.0000000001f)
				? diferencia / distancia : glm::vec2(1.0f, 0.0f);
			const float velocitatNormalInicial = glm::dot(
				velocitats[j] - velocitats[i], normal);

			ContacteBola& contacte = contactes[nombreContactes++];
			contacte.a = i;
			contacte.b = j;
			contacte.normal = normal;
			contacte.impulsAcumulat = 0.0f;
			// La restitucio es fixa amb la velocitat previa al contacte. Els
			// contactes inicialment en repòs poden transmetre impuls quan reben
			// la compressio de les boles veines, pero no reben rebot artificial.
			contacte.velocitatObjectiu = (velocitatNormalInicial < -velocitatImpacteMinima)
				? -restitucioBoles * velocitatNormalInicial : 0.0f;
			contacte.contacteRegistrat = false;
		}
	}
	bool soXocBolesAquestPas = false;
	// 3. Solver de contactes amb impuls acumulat (projected Gauss-Seidel).
	// Cada passada actualitza l'impuls net de cada parella; nomes s'aplica
	// la diferencia respecte a l'impuls ja acumulat. Aixi es pot propagar un
	// xoc simultani per tot el rack sense duplicar impulsos ni crear energia.
	const int iteracionsImpuls = 32;
	for (int iteracio = 0; iteracio < iteracionsImpuls; ++iteracio)
	{
		for (int c = 0; c < nombreContactes; ++c)
		{
			ContacteBola& contacte = contactes[c];
			const int i = contacte.a;
			const int j = contacte.b;
			if (!actives[i] || !actives[j]) continue;

			const float massaA = massaPeca(i);
			const float massaB = massaPeca(j);
			const float sumaInversesMassa = 1.0f / massaA + 1.0f / massaB;
			const float velocitatNormal = glm::dot(
				velocitats[j] - velocitats[i], contacte.normal);
			const float deltaImpuls =
				(contacte.velocitatObjectiu - velocitatNormal) / sumaInversesMassa;
			const float impulsAnterior = contacte.impulsAcumulat;
			contacte.impulsAcumulat = (std::max)(0.0f, impulsAnterior + deltaImpuls);
			const float impulsAplicat = contacte.impulsAcumulat - impulsAnterior;

			if (std::abs(impulsAplicat) > 0.0000001f)
			{
				const glm::vec2 impuls = impulsAplicat * contacte.normal;
				velocitats[i] -= impuls / massaA;
				velocitats[j] += impuls / massaB;
			}

			// Nomes comptem una vegada el contacte directe amb la blanca,
			// quan el solver aplica un impuls positiu a aquesta parella.
			if (impulsAplicat > 0.0000001f)
			{
				// Nomes al primer break i nomes entre dues boles de color.
				// El pla de la taula es XZ; per tant la rotacio del pla es al voltant de Y.
				// Estat 2 evita repetir-la mentre aquesta mateixa parella continuï en contacte.
				if (m_variacioAngularBreakActiva && i > 0 && j > 0 &&
					m_estatContacteBreak[i][j] != 2)
				{
					const glm::vec3 eixRotacioXZ(0.0f, 1.0f, 0.0f);
					const float angleBolaA = GeneraAngleAleatoriBreak();
					const float angleBolaB = GeneraAngleAleatoriBreak();

					// A mes de canviar l'orientacio visual, desviem la trajectoria
					// de cada bola girant el seu vector de velocitat en el pla de la taula.
					// La magnitud de la velocitat es conserva; nomes canvia la direccio.
					const float cosAngleA = std::cos(angleBolaA);
					const float sinAngleA = std::sin(angleBolaA);
					const glm::vec2 velocitatOriginalA = velocitats[i];
					velocitats[i] = glm::vec2(
						cosAngleA * velocitatOriginalA.x - sinAngleA * velocitatOriginalA.y,
						sinAngleA * velocitatOriginalA.x + cosAngleA * velocitatOriginalA.y);

					const float cosAngleB = std::cos(angleBolaB);
					const float sinAngleB = std::sin(angleBolaB);
					const glm::vec2 velocitatOriginalB = velocitats[j];
					velocitats[j] = glm::vec2(
						cosAngleB * velocitatOriginalB.x - sinAngleB * velocitatOriginalB.y,
						sinAngleB * velocitatOriginalB.x + cosAngleB * velocitatOriginalB.y);

					// Mantenim tambe el gir visual de les dues boles.
					rotacioBolesColor[i - 1] =
						glm::rotate(glm::mat4(1.0f), angleBolaA, eixRotacioXZ) * rotacioBolesColor[i - 1];
					rotacioBolesColor[j - 1] =
						glm::rotate(glm::mat4(1.0f), angleBolaB, eixRotacioXZ) * rotacioBolesColor[j - 1];
					m_estatContacteBreak[i][j] = 2;
				}

				if (!soXocBolesAquestPas)
				{
					SoXocBoles();
					soXocBolesAquestPas = true;
				}

				// Nomes comptem una vegada el contacte directe amb la blanca.
				if (!contacte.contacteRegistrat)
				{
					if (i == 0)
					{
						partidaDosJugadors.registraContacte(j);
						contacte.contacteRegistrat = true;
					}
					else if (j == 0)
					{
						partidaDosJugadors.registraContacte(i);
						contacte.contacteRegistrat = true;
					}
				}
			}
		}
	}

	// Actualitzem el cicle de vida dels contactes de boles de color.
	// Quan una parella desapareix de la deteccio, torna a estat 0 i podra
	// rebre una nova variacio si torna a xocar durant aquest primer break.
	if (m_variacioAngularBreakActiva)
	{
		for (int i = 1; i < 16; ++i)
		{
			for (int j = i + 1; j < 16; ++j)
			{
				if (!contactesColorAquestPas[i][j])
					m_estatContacteBreak[i][j] = 0;
				else if (m_estatContacteBreak[i][j] == 0)
					m_estatContacteBreak[i][j] = 1;
			}
		}
	}

	// 4. Correccio de posicio separada dels impulsos: evita superposicions
	// sense injectar energia ni alterar les velocitats ja resoltes.
	const float toleranciaPenetracio = 0.0005f;
	const float percentatgeCorreccio = 0.80f;
	const int iteracionsPosicio = 8;
	for (int iteracio = 0; iteracio < iteracionsPosicio; ++iteracio)
	{
		for (int c = 0; c < nombreContactes; ++c)
		{
			const ContacteBola& contacte = contactes[c];
			const int i = contacte.a;
			const int j = contacte.b;
			if (!actives[i] || !actives[j]) continue;

			const glm::vec2 diferencia = posicions[j] - posicions[i];
			const float distancia2 = glm::dot(diferencia, diferencia);
			const float distancia = std::sqrt((std::max)(distancia2, 0.0000000001f));
			const float penetracio = diametre - distancia;
			if (penetracio <= toleranciaPenetracio) continue;

			const glm::vec2 normal = (distancia2 > 0.0000000001f)
				? diferencia / distancia : glm::vec2(1.0f, 0.0f);
			const float magnitudCorreccio =
				(percentatgeCorreccio * (penetracio - toleranciaPenetracio)) * 0.5f;
			const glm::vec2 correccio = magnitudCorreccio * normal;
			if (fisicaEscacs) {
				const float invA = 1.0f / massaPeca(i), invB = 1.0f / massaPeca(j);
				posicions[i] -= correccio * (2.0f * invA / (invA + invB));
				posicions[j] += correccio * (2.0f * invB / (invA + invB));
			}
			else {
				posicions[i] -= correccio;
				posicions[j] += correccio;
			}
		}
	}

	// 5. Eliminem residus numerics de velocitat i desem l'estat per al dibuix.
	for (int i = 0; i < 16; ++i)
	{
		if (!actives[i]) continue;
		if (glm::dot(velocitats[i], velocitats[i]) < velocitatMinima * velocitatMinima)
			velocitats[i] = glm::vec2(0.0f, 0.0f);
	}

	posicioBolaBlancaX = posicions[0].x;
	posicioBolaBlancaY = posicions[0].y;
	velocitatBolaBlancaX = velocitats[0].x;
	velocitatBolaBlancaY = velocitats[0].y;
	bolaBlancaActiva = actives[0];
	for (int i = 1; i < 16; ++i)
	{
		posicioBolesColor[i - 1] = posicions[i];
		velocitatBolesColor[i - 1] = velocitats[i];
		bolesColorActives[i - 1] = actives[i];
	}

	if (m_variacioAngularBreakActiva && BolesAturadesBillar())
		FinalitzaPrimerTirBreak();
}

/* ------------------------------------------------------------------------- */
/*                         TIMER (ANIMACIO)                                  */
/* ------------------------------------------------------------------------- */
void CEntornVGIView::OnTimer(UINT_PTR nIDEvent)
{
	if (nIDEvent == 5001)
	{
		KillTimer(5001);
		if (m_menuPendentInicialitzar)
		{
			m_menuPendentInicialitzar = false;
			PreparaMenuInicial();
			InvalidateRect(NULL, FALSE);
		}
		return;
	}
	// Temporitzador del billar
	if (nIDEvent == 5000)
	{
		// Si sortim del billar, parem el seu temporitzador
		if (objecte != BILLAR)
		{
			KillTimer(5000);
			return;
		}
		if (MenuActiu())
		{
			espaiClassicBloquejat = true;
			if (modeJocActual == MODE_FUTBOL) futbol.pausa();
			m_carregantEspai = false;
			if (::GetFocus() == m_hWnd) ::SetCursor(::LoadCursor(NULL, IDC_ARROW));
			// L'armadillo continua en l'animacio d'espera al fons del menu.
			m_skinBlanca.TickIdle((std::min)(0.1f, (GetTickCount64() - ultimTempsBillar) / 1000.0f));
			ultimTempsBillar = GetTickCount64();
			InvalidateRect(NULL, false);
			return;
		}

		// El rellotge de renderitzat nomes alimenta l'acumulador. La fisica
		// s'executa sempre amb passos exactes de 1/240 s, independentment dels FPS.
		ULONGLONG tempsActual = GetTickCount64();
		float deltaTemps = (tempsActual - ultimTempsBillar) / 1000.0f;
		ultimTempsBillar = tempsActual;
		deltaTemps = (std::max)(0.0f, (std::min)(deltaTemps, 0.10f));
		m_segonsPartida += deltaTemps;
		tempsAcumulatBillar += deltaTemps;
		if (modeJocActual == MODE_FUTBOL) {
			DWORD pid = 0; ::GetWindowThreadProcessId(::GetForegroundWindow(), &pid);
			if (pid == ::GetCurrentProcessId()) {
				auto premut = [](int tecla) {return (::GetAsyncKeyState(tecla) & 0x8000) != 0; };
				const bool movimentAbans = futbol.moviment;
				int sons = futbol.actualitza(deltaTemps, premut(VK_SPACE) && m_futbolFitxaSeleccionada, premut('A'), premut('D'), premut('Q'), premut('E'), premut('R'));
				// Les fletxes mantenen la navegacio actual entre fitxes; A/D ajusten l'angle.
				if (!movimentAbans && futbol.moviment) m_futbolFitxaSeleccionada = false;
				if (futbol.disponible() && !futbol.ratoliCarrega) m_futbolFitxaSeleccionada = true;
				if (sons & 1)SoXocBoles(); if (sons & 2)SoXocBanda(); if (sons & 4)SoBolaForat(); if (sons & 8)SoCopTac();
				if (futbol.guanyador && futbol.esperaGol <= 0) { m_enMenu = true; m_pausa = false; m_menu.RegistraResultat(2, futbol.guanyador, (int)futbol.temps, futbol.gols[0], futbol.gols[1]); m_menu.MostraVictoria(futbol.guanyador); }
			}
			else { futbol.pausa(); if (::GetCapture() == m_hWnd) ReleaseCapture(); ratoliInicialitzat = false; }
			if (::GetFocus() == m_hWnd) { CPoint pt; ::GetCursorPos(&pt); ScreenToClient(&pt); CRect area; GetClientRect(&area); if (area.PtInRect(pt)) OnSetCursor(this, HTCLIENT, WM_MOUSEMOVE); }
			InvalidateRect(NULL, false); return;
		}
		if (modeJocActual == MODE_CLASSIC)
		{
			// Alternativa al WM_KEYDOWN/UP quan el contenidor MFC intercepta Espai.
			DWORD pid = 0;
			::GetWindowThreadProcessId(::GetForegroundWindow(), &pid);
			if (pid == ::GetCurrentProcessId())
				ActualitzaEspaiClassic((::GetAsyncKeyState(VK_SPACE) & 0x8000) != 0);
			else
			{
				if (m_carregantEspai) { m_carregantEspai = false; velocitatTacPunta = 0.0f; }
				espaiClassicBloquejat = true;
			}
		}
		if (::GetFocus() == m_hWnd)
		{
			CPoint pt; ::GetCursorPos(&pt); ScreenToClient(&pt);
			CRect area; GetClientRect(&area);
			if (area.PtInRect(pt))
				OnSetCursor(this, HTCLIENT, WM_MOUSEMOVE);
		}
		if (m_carregantEspai)
		{
			// VGI_FISICA_FUTURISTA_V2
			if (modeJocActual == MODE_CLASSIC)
			{
				m_tempsCarregaEspai = (std::min)(1.45f, m_tempsCarregaEspai + deltaTemps);
				const float fraccioCarrega = m_tempsCarregaEspai / 1.45f;
				velocitatTacPunta = 0.55f + 2.95f * std::pow(fraccioCarrega, 1.06f);
			}
			else
			{
				m_tempsCarregaEspai = (std::min)(1.6f, m_tempsCarregaEspai + deltaTemps);
				velocitatTacPunta = 0.65f + 2.85f * (m_tempsCarregaEspai / 1.6f);
			}
		}
		for (int i = 0; i < 16; ++i)
			m_tempsForat[i] = (std::max)(0.0f, m_tempsForat[i] - deltaTemps);
		m_tempsAvisPartida = (std::max)(0.0f, m_tempsAvisPartida - deltaTemps);

		if (animantTir)
		{
			tempsAnimacioTac += deltaTemps;
			if (!tirAplicat && tempsAnimacioTac >= 0.15f)
			{
				// Impacte tac-blanca modelat per quantitat de moviment.
				// Masses aproximades: bola reglamentaria 0.17 kg i massa
				// efectiva del tac 0.50 kg. Les velocitats internes estan en
				// unitats de taula/s; convertim a SI per calcular la força en N.
				const float massaBolaKg = 0.170f;
				const float massaTacEfectivaKg = 0.500f;
				const float metresPerUnitatTaula = 2.54f / 9.68f;
				const float restitucioTac = modeJocActual == MODE_CLASSIC ? 0.76f : 0.82f;
				// Temps mitja aproximat d'impacte tac-bola (1-2 ms).
				const float tempsContacteTac = modeJocActual == MODE_CLASSIC ? 0.0018f : 0.0015f;
				const float velocitatTacMetresSegon =
					velocitatTacPunta * metresPerUnitatTaula;
				const float massaReduida = 1.0f /
					(1.0f / massaTacEfectivaKg + 1.0f / massaBolaKg);
				const float impulsTac = (1.0f + restitucioTac) *
					massaReduida * velocitatTacMetresSegon;
				const float forcaMitjanaTacN = impulsTac / tempsContacteTac;
				const float velocitatBolaMetresSegon =
					(forcaMitjanaTacN * tempsContacteTac) / massaBolaKg;
				const float velocitatBolaUnitatsTaulaSenseClamp = velocitatBolaMetresSegon / metresPerUnitatTaula;
				const bool tortugaLenta = modeJocActual == MODE_CLASSIC &&
					m_skinBlanca.SkinActual() == 3; // Registre: Classica, Armadillo, Pingui, Tortuga
				const float velocitatBolaUnitatsTaula = modeJocActual == MODE_CLASSIC ?
					(std::min)(4.70f, velocitatBolaUnitatsTaulaSenseClamp) * (tortugaLenta ? 0.80f : 1.0f) : velocitatBolaUnitatsTaulaSenseClamp;
				const glm::vec2 direccioTir(std::cos(angleTac), std::sin(angleTac));
				SoCopTac();
				velocitatBolaBlancaX = direccioTir.x * velocitatBolaUnitatsTaula;
				velocitatBolaBlancaY = direccioTir.y * velocitatBolaUnitatsTaula;
				m_tornarCameraTir = !modeCameraBillar && m_cameraAct == CAM_TIR;
				OnCameraSuperior();
				tirAplicat = true;

				// Obrim la finestra nomes en aplicar el primer break de la partida.
				if (m_primerTirBreakPendent && modeJocActual == MODE_CLASSIC)
				{
					ReiniciaEstatContactesBreak();
					m_variacioAngularBreakActiva = true;
				}
			}
			if (tempsAnimacioTac >= 0.32f)
				animantTir = false;
		}

		const float pasFix = modeJocActual == MODE_CLASSIC ? 1.0f / 300.0f : 1.0f / 240.0f;
		acumuladorFisicaBillar += deltaTemps;
		while (acumuladorFisicaBillar >= pasFix)
		{
			ActualitzaFisicaBillar(pasFix);
			acumuladorFisicaBillar -= pasFix;
		}

		if (m_variacioAngularBreakActiva && BolesAturadesBillar())
			FinalitzaPrimerTirBreak();

		if (partidaDosJugadors.tirEnCurs() && tirAplicat && !animantTir && BolesAturadesBillar())
		{
			velocitatTacPunta = 0.0f;
			const bool grupPendent = partidaDosJugadors.grupJugador(1) == 0;
			const ReglesDosJugadors::Resultat resultat = partidaDosJugadors.finalitzaTir();
			m_avisEsFalta = resultat == ReglesDosJugadors::Resultat::Falta;
			m_tempsAvisPartida = 3.3f;
			if (resultat == ReglesDosJugadors::Resultat::Falta)
			{
				switch (partidaDosJugadors.motiuUltimaFalta())
				{
				case ReglesDosJugadors::MotiuFalta::BlancaEmbocada: m_avisPartida = L"FALTA: BLANCA EMBOCADA - 2 TIRS"; break;
				case ReglesDosJugadors::MotiuFalta::SenseContacte: m_avisPartida = L"FALTA: SENSE CONTACTE - 2 TIRS"; break;
				case ReglesDosJugadors::MotiuFalta::ContacteIncorrecte: m_avisPartida = L"FALTA: BOLA INCORRECTA - 2 TIRS"; break;
				case ReglesDosJugadors::MotiuFalta::SenseBanda: m_avisPartida = L"FALTA: SENSE BANDA - 2 TIRS"; break;
				default: m_avisPartida = L"FALTA: 2 TIRS AL RIVAL"; break;
				}
				if (partidaDosJugadors.blancaEnMa()) {
					RecolocaBolaBlancaBillar();
					if (modeJocActual == MODE_CLASSIC) {
						m_tornarCameraTir = false;
						OnCameraSuperior();
					}
				}
			}
			else if (resultat == ReglesDosJugadors::Resultat::CanviTorn)
				m_avisPartida = L"TORN DEL JUGADOR " + std::to_wstring(partidaDosJugadors.jugadorActual());
			else if (resultat == ReglesDosJugadors::Resultat::Continua) {
				if (modeJocActual == MODE_ESCACS) {
					const int bonus = partidaDosJugadors.bonusEscacs();
					const int tipus = partidaDosJugadors.pecaBonusEscacs();
					const wchar_t* noms[] = { L"PEO", L"ALFIL", L"TORRE", L"CAVALL", L"DAMA", L"REI", L"PEO" };
					if (bonus > 0) m_avisPartida = std::wstring(tipus >= 0 && tipus < 7 ? noms[tipus] : L"CAPTURES") + L": +" + std::to_wstring(bonus) + L" TIRS";
					else m_avisPartida = L"TIRS RESTANTS: " + std::to_wstring(partidaDosJugadors.tirsDisponibles());
				}
				else m_avisPartida = partidaDosJugadors.tirsDisponibles() > 1 ? L"ENCARA TENS 2 TIRS" : L"CONTINUES JUGANT";
			}
			else if (resultat == ReglesDosJugadors::Resultat::Victoria)
				m_avisPartida = L"VICTORIA!";
			else if (resultat == ReglesDosJugadors::Resultat::Derrota)
				m_avisPartida = modeJocActual == MODE_ESCACS ? L"REI EMBOCAT INCORRECTAMENT: DERROTA" : L"NEGRA INCORRECTA: DERROTA";
			else m_avisPartida.clear();
			if (modeJocActual == MODE_CLASSIC && grupPendent && partidaDosJugadors.grupJugador(1) != 0)
				m_avisPartida = partidaDosJugadors.grupJugador(1) == 2 ?
				L"J1: RATLLADES | J2: LLISES" : L"J1: LLISES | J2: RATLLADES";
			if (resultat == ReglesDosJugadors::Resultat::RepetirTrencada)
			{
				ReiniciaBolesBillar();
				MostraEstatPartida(_T("Negra a la trencada: repetim"));
			}
			else
			{
				if (!bolaBlancaActiva) RecolocaBolaBlancaBillar();
				CString nota;
				if (resultat == ReglesDosJugadors::Resultat::Falta) nota = _T("Falta: canvi de torn");
				else if (resultat == ReglesDosJugadors::Resultat::CanviTorn) nota = _T("Canvi de torn");
				else if (resultat == ReglesDosJugadors::Resultat::Continua) nota = _T("Torna a tirar");
				else if (resultat == ReglesDosJugadors::Resultat::Derrota) nota = _T("Negra abans d'hora o amb falta");
				MostraEstatPartida(nota);
				if (partidaDosJugadors.guanyador() != 0)
				{
					m_enMenu = true;
					m_pausa = false;
					m_menu.RegistraResultat(modeJocActual == MODE_ESCACS ? 1 : 0, partidaDosJugadors.guanyador(), (int)m_segonsPartida);
					m_menu.MostraVictoria(partidaDosJugadors.guanyador(), modeJocActual == MODE_ESCACS ? (resultat == ReglesDosJugadors::Resultat::Victoria ? 1 : 2) : 0);
				}
			}
		}

		if (!bolaBlancaActiva && !partidaDosJugadors.tirEnCurs() && BolesAturadesBillar())
			RecolocaBolaBlancaBillar();

		// --- SKIN DE LA BOLA BLANCA: l'estat visual es DERIVA dels flags existents (nomes lectura).
		//     No s'escriu res a la fisica ni al gestor de torns.
		{
			IntencioSkinBlanca intencioSkin;
			intencioSkin.blancaViva = bolaBlancaActiva;
			intencioSkin.apuntant = carregantTir || m_carregantEspai;
			intencioSkin.tirEnProces = animantTir && !tirAplicat;
			intencioSkin.rodant = tirAplicat && partidaDosJugadors.tirEnCurs();
			m_skinBlanca.Actualitza(intencioSkin, deltaTemps);
		}

		if (m_tornarCameraTir && !MenuActiu() && !animantTir &&
			!partidaDosJugadors.tirEnCurs() && BolesAturadesBillar())
		{
			bool animacioForatPendent = false;
			for (int i = 0; i < 16; ++i)
				if (m_tempsForat[i] > 0.0f) animacioForatPendent = true;
			if (!animacioForatPendent)
			{
				m_tornarCameraTir = false;
				OnCameraTir();
			}
		}

		// Comprovem aproximadament cada segon que funciona
		if (tempsAcumulatBillar >= 1.0f)
		{
			TRACE(_T("T17: El rellotge del billar funciona!\n"));
			tempsAcumulatBillar = 0.0f;
		}

		// Tornem a dibuixar l'escena
		InvalidateRect(NULL, false);
		return;
	}

	// TODO: Agregue aquí su código de controlador de mensajes o llame al valor predeterminado
	if (anima) {
		// Codi de tractament de l'animació quan transcorren els ms. del crono.

		// Crida a OnPaint() per redibuixar l'escena
		InvalidateRect(NULL, false);
	}
	else if (satelit) {	// OPCIÓ SATÈLIT: Increment OPV segons moviments mouse.
		if (camera == CAM_ESFERICA)
		{	//OPV.R = OPV.R + m_EsfeIncEAvall.R;
			OPV.alfa = OPV.alfa + m_EsfeIncEAvall.alfa;
			while (OPV.alfa > 360.0) OPV.alfa = OPV.alfa - 360;	while (OPV.alfa < 0.0) OPV.alfa = OPV.alfa + 360;
			OPV.beta = OPV.beta + m_EsfeIncEAvall.beta;
			while (OPV.beta > 360.0) OPV.beta = OPV.beta - 360;	while (OPV.beta < 0) OPV.beta = OPV.beta + 360.0;
		}
		else if (camera == CAM_GEODE)
		{	//OPV.R = OPV.R + m_EsfeIncEAvall.R;
			OPV_G.alfa = OPV_G.alfa + m_EsfeIncEAvall.alfa * 0.5;
			while (OPV_G.alfa > 360.0) OPV_G.alfa = OPV_G.alfa - 360.0;
			while (OPV_G.alfa < 0) OPV_G.alfa = OPV_G.alfa + 360.0;
			OPV_G.beta = OPV_G.beta + m_EsfeIncEAvall.beta * 0.5;
			while (OPV_G.beta > 360.0) OPV_G.beta = OPV.beta - 360.0;
			while (OPV_G.beta < 0.0) OPV_G.beta = OPV_G.beta + 360.0;
		}

		// Crida a OnPaint() per redibuixar l'escena
		InvalidateRect(NULL, false);
	}
	// EntornVGI. QUATERNIONS: Animació Objecte Rígid per Quaternions
	else if (animaQ)
	{	// CAL FER: Animació sense fi a partir qI i qF amb interpolació lineal o esfèrica.

		// Crida a OnPaint() per redibuixar l'escena
		InvalidateRect(NULL, false);
	}
	// EntornVGI. ROBOT: Animació Robot Articulat
	else if (objecte == ROBOT && animaR)
	{	// CAL FER: Animació sense fi a partir de dues o tres posicios clau del robot.posicions

		// Crida a OnPaint() per redibuixar l'escena
		InvalidateRect(NULL, false);
	}

	CView::OnTimer(nIDEvent);
}

/* ------------------------------------------------------------------------- */
/*   RECURSOS DE MENU (persianes) DE L'APLICACIO:                            */
/*					1. ARXIUS												 */
/*					4. CÀMERA: Esfèrica (Mobil, Zoom, ZoomO, Satelit), Navega*/
/*					5. VISTA: Pan, Eixos i Grid							     */
/*					6. PROJECCIÓ                                             */
/*					7. OBJECTE					                             */
/*					8. TRANSFORMA											 */
/*					9. OCULTACIONS											 */
/*				   10. IL.LUMINACIÓ											 */
/*				   11. LLUMS												 */
/*				   12. SHADERS												 */
/* ------------------------------------------------------------------------- */

/* ------------------------------------------------------------------------- */
/*					1. ARXIUS 												 */
/* ------------------------------------------------------------------------- */


// OnArxiuObrirFractal(): Obrir fitxer Fractal
void CEntornVGIView::OnArxiuObrirFractal()
{
	// TODO: Agregue aquí su código de controlador de comandos
	// Entorn VGI: Obrir diàleg de lectura de fitxer (fitxers (*.MNT)
	CFileDialog openMunt(TRUE, NULL, NULL,
		OFN_FILEMUSTEXIST | OFN_HIDEREADONLY,
		_T("MNT Files(*.mnt)|*.mnt|Error Files (*.err)|*err|All Files (*.*)|*.*||"));;

	if (openMunt.DoModal() != IDOK) return;	// stay with old data file
	else {
		nom = openMunt.GetPathName();

		// Entorn VGI: Variable de tipus CString 'nom' conté el nom del fitxer seleccionat

		// Entorn VGI: Conversió de la variable CString nom a la variable char *nomfitx, 
		//		compatible amb  les funcions de càrrega de fitxers fractals
		char* nomfitx = CString2Char(nom);

		// Entorn VGI: Variable de tipus char *nomfitx conté el nom del fitxer seleccionat


	}
	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}








// Obrir fitxer que conté paràmetres Font de Llum (fitxers .lght)
void CEntornVGIView::OnArxiuObrirFontLlum()
{
	// TODO: Agregue aquí su código de controlador de comandos
	// Entorn VGI: Obrir diàleg de lectura de fitxer
	CFileDialog openSourcL(TRUE, NULL, NULL,
		OFN_FILEMUSTEXIST | OFN_HIDEREADONLY,
		_T("LGHT Files(*.lght)|*.lght|Error Files (*.err)|*err|All Files (*.*)|*.*||"));;

	if (openSourcL.DoModal() != IDOK)	return;  // stay with old data file
	else {
		nom = openSourcL.GetPathName();

		// Entorn VGI: Variable de tipus CString 'nom' conté el nom del fitxer seleccionat

		// Entorn VGI: Conversió de la variable CString nom a la variable char *nomfitx, 
		//		compatible amb  les funcions de càrrega de fitxers fractals
		char* nomfitx = CString2Char(nom);

		bool err = llegir_FontLlum(nomfitx); // Llegir Fitxer de Paràmetres Font de Llum
	}

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}


// OnArchivoObrirFitxerObj: Obrir fitxer en format gràfic OBJ
void CEntornVGIView::OnArxiuObrirOBJ()
{
	// TODO: Agregue aquí su código de controlador de comandos
	//if (ObOBJ != NULL) delete ObOBJ;

	// Entorn VGI: Obrir diàleg de lectura de fitxer
	CFileDialog openOBJ(TRUE, NULL, NULL,
		OFN_FILEMUSTEXIST | OFN_HIDEREADONLY,
		_T("OBJ Files(*.obj)|*.obj|Error Files (*.err)|*err|All Files (*.*)|*.*||"));;

	if (openOBJ.DoModal() != IDOK)	return;  // stay with old data file
	else {
		nom = openOBJ.GetPathName();

		objecte = OBJOBJ;	textura = true;		tFlag_invert_Y = false;

		// Entorn VGI: Variable de tipus CString 'nom' conté el nom del fitxer seleccionat

		// Entorn VGI: Conversió de la variable CString nom a la variable char *nomfitx, 
		//		compatible amb  les funcions de càrrega de fitxers fractals
		char* nomfitx = CString2Char(nom);

		// i carreguem
		wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);	// Activem contexte OpenGL

		if (ObOBJ == NULL) ObOBJ = ::new COBJModel;
		else { // Si instància ja s'ha utilitzat en un objecte OBJ
			ObOBJ->netejaVAOList_OBJ();		// Netejar VAO, EBO i VBO
			ObOBJ->netejaTextures_OBJ();	// Netejar buffers de textures
		}

		int error = ObOBJ->LoadModel(nomfitx);			// Carregar objecte OBJ amb textura com a varis VAO's

		//	Pas de paràmetres textura al shader
		glUniform1i(glGetUniformLocation(shader_programID, "textur"), textura);
		glUniform1i(glGetUniformLocation(shader_programID, "flag_invert_y"), tFlag_invert_Y);

		wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);	// Desactivem contexte OpenGL
	}

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}


// OnArxiuObrirSkybox(): Obrir fitxers del SkyBox
void CEntornVGIView::OnArxiuObrirSkybox()
{
	// TODO: Agregue aquí su código de controlador de comandos
	CString folderPath;
	std::vector<std::string> faces;

	// Entorn VGI: Obrir diàleg de lectura de directori (carpeta) on estan els fitxers del skybox
	CFolderPickerDialog folderPickerDialog(NULL, OFN_FILEMUSTEXIST | OFN_ALLOWMULTISELECT | OFN_ENABLESIZING, this,
		sizeof(OPENFILENAME));

	// EntornVGI: En variable folderPath tenim la carpeta que contçe els fitxers de Skybox
	if (folderPickerDialog.DoModal() == IDOK) folderPath = folderPickerDialog.GetPathName();

	// Entorn VGI: Activació el contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);

	// Càrrega VAO Skybox Cube
	if (skC_VAOID.vaoId == 0) skC_VAOID = loadCubeSkybox_VAO();
	Set_VAOList(CUBE_SKYBOX, skC_VAOID);

	// Càrrega del fitxer right (+X <--> posx <--> right)
	CString facesCS = folderPath;
	facesCS += "\\right.jpg";
	// Convert a TCHAR string to a LPCSTR
	CT2CA pszConvertedAnsiString(facesCS);
	// construct a std::string using the LPCSTR input
	std::string facesS1(pszConvertedAnsiString);
	faces.push_back(facesS1);

	// Càrrega del fitxer left (-X <--> negx <--> left)
	facesCS = folderPath;
	facesCS += "\\left.jpg";
	// Convert a TCHAR string to a LPCSTR
	CT2CA pszConvertedAnsiString2(facesCS);
	// Construct a std::string using the LPCSTR input
	std::string facesS2(pszConvertedAnsiString2);
	faces.push_back(facesS2);

	// Càrrega del fitxer top (+Y <--> posy <--> top)
	facesCS = folderPath;
	facesCS += "\\top.jpg";
	// Convert a TCHAR string to a LPCSTR
	CT2CA pszConvertedAnsiString3(facesCS);
	// Construct a std::string using the LPCSTR input
	std::string facesS3(pszConvertedAnsiString3);
	faces.push_back(facesS3);

	// Càrrega del fitxer bottom (-Y <--> negy <--> bottom)
	facesCS = folderPath;
	facesCS += "\\bottom.jpg";
	// Convert a TCHAR string to a LPCSTR
	CT2CA pszConvertedAnsiString4(facesCS);
	// Construct a std::string using the LPCSTR input
	std::string facesS4(pszConvertedAnsiString4);
	faces.push_back(facesS4);

	// Càrrega del fitxer front (+Z <--> posz <--> front)
	facesCS = folderPath;
	facesCS += "\\front.jpg";
	// Convert a TCHAR string to a LPCSTR
	CT2CA pszConvertedAnsiString5(facesCS);
	// Construct a std::string using the LPCSTR input
	std::string facesS5(pszConvertedAnsiString5);
	faces.push_back(facesS5);

	// Càrrega del fitxer back (-Z <--> negz <--> back)
	facesCS = folderPath;
	facesCS += "\\back.jpg";
	// Convert a TCHAR string to a LPCSTR
	CT2CA pszConvertedAnsiString6(facesCS);
	// construct a std::string using the LPCSTR input
	std::string facesS6(pszConvertedAnsiString6);
	faces.push_back(facesS6);

	/*
			if (!cubemapTexture)
			{	// load Skybox textures
				// -------------
				std::vector<std::string> faces =
				{ ".\\textures\\skybox\\right.jpg",
					".\\textures\\skybox\\left.jpg",
					".\\textures\\skybox\\top.jpg",
					".\\textures\\skybox\\bottom.jpg",
					".\\textures\\skybox\\front.jpg",
					".\\textures\\skybox\\back.jpg"
				};
	*/
	cubemapTexture = loadCubemap(faces);
	//	}

// Entorn VGI: Desactivació del contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);

}


/* -------------------------------------------------------------------------------- */
/*					4. CÀMERA: Esfèrica (Mobil, Zoom, ZoomO, Satelit), Navega       */
/* -------------------------------------------------------------------------------- */



// CÀMERA: Mode Esfèrica (Càmera esfèrica en polars-opció booleana)
void CEntornVGIView::OnCameraEsferica()
{
	// TODO: Agregue aquí su código de controlador de comandos
	camera = CAM_ESFERICA;

	// Inicialitzar paràmetres Càmera Esfèrica
	OPV.R = 15.0;		OPV.alfa = 0.0;		OPV.beta = 0.0;				// Origen PV en esfèriques
	mobil = true;		zzoom = true;		satelit = false;
	Vis_Polar = POLARZ;

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateCameraEsferica(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (camera == CAM_ESFERICA) 	pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// CÀMERA--> ESFERICA: Mobil. Punt de Vista Interactiu (opció booleana)
void CEntornVGIView::OnCameraMobil()
{
	// TODO: Agregue aquí su código de controlador de comandos
	if ((projeccio != ORTO) || (projeccio != CAP) && (camera == CAM_ESFERICA || camera == CAM_GEODE))  mobil = !mobil;
	// Desactivació de Transformacions Geomètriques via mouse 
	//		si Visualització Interactiva activada.	
	if (mobil) {
		transX = false;	transY = false; transZ = false;
	}

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateCameraMobil(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (mobil) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// CÀMERA--> ESFERICA: Zoom. Zoom Interactiu (opció booleana)
void CEntornVGIView::OnCameraZoom()
{
	// TODO: Agregue aquí su código de controlador de comandos
	if ((projeccio == PERSPECT) && (camera == CAM_ESFERICA || camera == CAM_GEODE)) zzoom = !zzoom;
	// Desactivació de Transformacions Geomètriques via mouse 
	//		si Zoom activat.
	if (zzoom) {
		transX = false;	transY = false;	transZ = false;
		zzoomO = false;
	}

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateCameraZoom(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (zzoom) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// CÀMERA--> ESFERICA: Zoom Orto. Zoom Interactiu en Ortogràfica (opció booleana)
void CEntornVGIView::OnCameraZoomOrto()
{
	// TODO: Agregue aquí su código de controlador de comandos
	if ((projeccio == ORTO) || (projeccio == AXONOM) && (camera == CAM_ESFERICA || camera == CAM_GEODE)) zzoomO = !zzoomO;
	// Desactivació de Transformacions Geomètriques via mouse 
	//	si Zoom activat
	if (zzoomO) {
		zzoom = false;
		transX = false;	transY = false;	transZ = false;
	}

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateCameraZoomOrto(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (zzoomO) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// CÀMERA--> ESFERICA: Satèlit. Vista interactiva i animada en que increment de movimen és activat per mouse (opció booleana)
void CEntornVGIView::OnCameraSatelit()
{
	// TODO: Agregue aquí su código de controlador de comandos
	if ((projeccio != CAP && projeccio != ORTO) && (camera == CAM_ESFERICA || camera == CAM_GEODE)) satelit = !satelit;
	if (satelit) {
		mobil = true;
		m_EsfeIncEAvall.alfa = 0.0;
		m_EsfeIncEAvall.beta = 0.0;
	}
	bool testA = anima;									// Testejar si hi ha alguna animació activa apart de Satèlit.
	if ((!satelit) && (!testA)) KillTimer(WM_TIMER);	// Si es desactiva Satèlit i no hi ha cap animació activa es desactiva el Timer.

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateCameraSatelit(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (satelit) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// CÀMERA--> ESFERICA: Polars Eix X cap amunt per a Visualització Interactiva
void CEntornVGIView::OnCameraPolarsX()
{
	// TODO: Agregue aquí su código de controlador de comandos
	if (projeccio != CAP) Vis_Polar = POLARX;

	// EntornVGI: Inicialitzar la càmera en l'opció NAVEGA (posició i orientació eixos)
	if (camera == CAM_NAVEGA) {
		opvN.x = 0.0;	opvN.y = 10.0;	opvN.z = 0.0;	 // opvN = (0,10,0)
		n[0] = 0.0;		n[1] = 0.0;		n[2] = 0.0;
		angleZ = 0.0;
	}

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateCameraPolarsX(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (Vis_Polar == POLARX) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// CÀMERA--> ESFERICA: Polars Eix Y cap amunt per a Visualització Interactiva
void CEntornVGIView::OnCameraPolarsY()
{
	// TODO: Agregue aquí su código de controlador de comandos
	if (projeccio != CAP) Vis_Polar = POLARY;

	// EntornVGI: Inicialitzar la càmera en l'opció NAVEGA (posició i orientació eixos)
	if (camera == CAM_NAVEGA) {
		opvN.x = 0.0;	opvN.y = 0.0;	opvN.z = 10.0; // opvN = (0,0,10)
		n[0] = 0.0;		n[1] = 0.0;		n[2] = 0.0;
		angleZ = 0.0;
	}

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateCameraPolarsY(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (Vis_Polar == POLARY) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}

void CEntornVGIView::OnCameraPolarsZ()
{
	// TODO: Agregue aquí su código de controlador de comandos
	if (projeccio != CAP) Vis_Polar = POLARZ;

	// EntornVGI: Inicialitzar la càmera en l'opció NAVEGA (posició i orientació eixos)
	if (camera == CAM_NAVEGA) {
		opvN.x = 10.0;	opvN.y = 0.0;	opvN.z = 0.0; // opvN = (10,0,0)
		n[0] = 0.0;		n[1] = 0.0;		n[2] = 0.0;
		angleZ = 0.0;
	}

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

// CÀMERA--> ESFERICA: Polars Eix Z cap amunt per a Visualització Interactiva
void CEntornVGIView::OnUpdateCameraPolarsZ(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (Vis_Polar == POLARZ) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// CÀMERA--> NAVEGA:  Mode de navegació sobre un pla amb botons de teclat o de mouse (nav) (opció booleana)
void CEntornVGIView::OnCameraNavega()
{
	// TODO: Agregue aquí su código de controlador de comandos
	if (projeccio != ORTO)
	{
		camera = CAM_NAVEGA;
		// Desactivació de zoom, mobil, Transformacions Geomètriques via mouse i pan 
		//		si navega activat
		mobil = false;	zzoom = false;	satelit = false;
		transX = false;	transY = false;	transZ = false;
		//pan = false;
		tr_cpv.x = 0.0;		tr_cpv.y = 0.0;		tr_cpv.z = 0.0;		// Inicialitzar a 0 desplaçament de pantalla
		tr_cpvF.x = 0.0;	tr_cpvF.y = 0.0;	tr_cpvF.x = 0.0;	// Inicialitzar a 0 desplaçament de pantalla

		// Incialitzar variables Navega segons configuració eixos en Polars
		if (Vis_Polar == POLARZ) {
			opvN.x = 10.0;	opvN.y = 0.0;	opvN.z = 0.0; // opvN = (10,0,0)
			n[0] = 0.0;		n[1] = 0.0;		n[2] = 0.0;
			angleZ = 0.0;
		}
		else if (Vis_Polar == POLARY) {
			opvN.x = 0.0;	opvN.y = 0.0;	opvN.z = 10.0; // opvN = (10,0,0)
			n[0] = 0.0;		n[1] = 0.0;		n[2] = 0.0;
			angleZ = 0.0;
		}
		else if (Vis_Polar == POLARX) {
			opvN.x = 0.0;	opvN.y = 10.0;	opvN.z = 0.0;	 // opvN = (0,10,0)
			n[0] = 0.0;		n[1] = 0.0;		n[2] = 0.0;
			angleZ = 0.0;
		}
	}

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateCameraNavega(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (camera == CAM_NAVEGA) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// OnCameraOrigenNavega(): Tornar a lloc d'origen per a càmera Navega
void CEntornVGIView::OnCameraOrigenNavega()
{
	// TODO: Agregue aquí su código de controlador de comandos
	if (camera == CAM_NAVEGA) {
		n[0] = 0.0;		n[1] = 0.0;		n[2] = 0.0;
		opvN.x = 10.0;	opvN.y = 0.0;		opvN.z = 0.0;
		angleZ = 0.0;
	}

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}


// CÀMERA-- > GEODE:  Mode de navegació centrat a l'origent mirant un punt en coord. esfèriques (R,alfa,beta) (opció booleana)
void CEntornVGIView::OnCameraGeode()
{
	// TODO: Agregue aquí su código de controlador de comandos
	if (projeccio != ORTO || projeccio != CAP) camera = CAM_GEODE;

	// Inicialitzar paràmetres Càmera Geode
	OPV_G.R = 0.0;		OPV_G.alfa = 0.0;	OPV_G.beta = 0.0;				// Origen PV en esfèriques
	mobil = true;		zzoom = true;		satelit = false;	pan = false;
	Vis_Polar = POLARZ;
	llumGL[5].encesa = true;

	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);	// Activem contexte OpenGL
	glFrontFace(GL_CW);
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL); // Desactivem contexte OpenGL

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateCameraGeode(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (camera == CAM_GEODE) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// OnCameraOrigenGeode(): Tornar a lloc d'origen per a càmera Geode
void CEntornVGIView::OnCameraOrigenGeode()
{
	// TODO: Agregue aquí su código de controlador de comandos
	// Inicialitzar paràmetres Càmera Geode
	OPV_G.R = 0.0;	OPV_G.alfa = 0.0;	OPV_G.beta = 0.0;				// Origen PV en esfèriques
	mobil = true;	zzoom = true;		zzoomO = false;		 satelit = false;	pan = false;
	Vis_Polar = POLARZ;

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}


/* -------------------------------------------------------------------------- */
/*					5. VISTA: Pantalla Completa, Pan i Eixos	              */
/* -------------------------------------------------------------------------- */


// VISTA -> FULLSCREEN: FullScreen (Pantalla Completa-opció booleana)
void CEntornVGIView::OnVistaFullScreen()
{
	// TODO: Agregue aquí su código de controlador de comandos
	if (!fullscreen)
	{	// I note that I go to full-screen mode
		fullscreen = true;
		// Remembers the address of the window in which the view was placed (probably a frame)
		saveParent = this->GetParent();
		// Assigns a view to a new parent - desktop
		this->SetParent(GetDesktopWindow());
		CRect rect; // it's about the dimensions of the desktop-desktop
		GetDesktopWindow()->GetWindowRect(&rect);
		// I set the window on the desktop
		MoveWindow(rect);
	}
	else {	// Switching off the full-screen mode
		fullscreen = false;
		// Assigns an old parent view
		this->SetParent(saveParent);
		CRect rect; // It's about the dimensions of the desktop-desktop
		// Get client screen dimensions
		saveParent->GetClientRect(&rect);
		// Changes the position and dimensions of the specified window.
		MoveWindow(rect, FALSE);
	}

	// Crida a OnPaint() per redibuixar l'escena
	SetFocus();
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateVistaFullScreen(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (fullscreen) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// VISTA -> PAN: Mode de Desplaçament horitzontal i vertical per pantalla del Punt de Vista (pan) (opció booleana)
void CEntornVGIView::OnVistaPan()
{
	// TODO: Agregue aquí su código de controlador de comandos
	if ((projeccio != ORTO) || (projeccio != CAP)) pan = !pan;
	// Desactivació de Transformacions Geomètriques via mouse i navega si pan activat
	if (pan) {
		mobil = true;		zzoom = true;
		transX = false;		transY = false;		transZ = false;
		//navega = false;
	}

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateVistaPan(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (pan) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// OnVistaOrigenPan(): Tornar a lloc d'origen Pan
void CEntornVGIView::OnVistaOrigenPan()
{
	// TODO: Agregue aquí su código de controlador de comandos
	if (pan) {
		fact_pan = 1;
		tr_cpv.x = 0;	tr_cpv.y = 0;	tr_cpv.z = 0;
	}

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}


// VISTA -> EIXOS: Visualitzar eixos coordenades món (opció booleana)
void CEntornVGIView::OnVistaEixos()
{
	// TODO: Agregue aquí su código de controlador de comandos
	eixos = !eixos;

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);

}

void CEntornVGIView::OnUpdateVistaEixos(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (eixos) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// VISTA --> SKYBOX: Visualitzar Skybox en l'escena (opció booleana)
void CEntornVGIView::OnVistaSkybox()
{
	// TODO: Agregue aquí su código de controlador de comandos
	SkyBoxCube = !SkyBoxCube;

	// Entorn VGI: Activació el contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);

	// Càrrega Shader Skybox
	if (!skC_programID) skC_programID = shader_SkyBoxC.loadFileShaders(".\\shaders\\skybox.VERT", ".\\shaders\\skybox.FRAG");

	// Càrrega VAO Skybox Cube
	if (skC_VAOID.vaoId == 0) skC_VAOID = loadCubeSkybox_VAO();
	Set_VAOList(CUBE_SKYBOX, skC_VAOID);

	if (!cubemapTexture)
	{	// load Skybox textures
		// -------------
		std::vector<std::string> faces =
		{ ".\\textures\\skybox\\right.jpg",
			".\\textures\\skybox\\left.jpg",
			".\\textures\\skybox\\top.jpg",
			".\\textures\\skybox\\bottom.jpg",
			".\\textures\\skybox\\front.jpg",
			".\\textures\\skybox\\back.jpg"
		};
		cubemapTexture = loadCubemap(faces);
	}

	// Entorn VGI: Activació el contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateVistaSkybox(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (SkyBoxCube) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}

/* ------------------------------------------------------------------------- */
/*					6. PROJECCIÓ                                             */
/* ------------------------------------------------------------------------- */


// PROJECCIÓ: Perspectiva
void CEntornVGIView::OnProjeccioPerspectiva()
{
	// TODO: Agregue aquí su código de controlador de comandos
	projeccio = PERSPECT;
	mobil = true;			zzoom = true;

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateProjeccioPerspectiva(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (projeccio == PERSPECT) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


/* ------------------------------------------------------------------------- */
/*					7. OBJECTE					                             */
/* ------------------------------------------------------------------------- */

// OBJECTE -> CAP: Cap objecte
void CEntornVGIView::OnObjecteCap()
{
	// TODO: Agregue aquí su código de controlador de comandos
	objecte = CAP;

	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);	// Activem contexte OpenGL

	netejaVAOList();						// Neteja Llista VAO.

	// Entorn VGI: Eliminar buffers de textures previs del vector texturesID[].
	for (int i = 0; i < NUM_MAX_TEXTURES; i++) {
		if (texturesID[i]) {
			glDeleteTextures(1, &texturesID[i]);
			texturesID[i] = 0;
		}
	}

	// Entorn VGI: Alliberar memòria i textures objecte OBJ, si creades.
	if (ObOBJ != NULL) {
		ObOBJ->netejaVAOList_OBJ();		// Netejar VAO, EBO i VBO
		ObOBJ->netejaTextures_OBJ();	// Netejar buffers de textures
	}

	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);	// Desactivem contexte OpenGL

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);

}

void CEntornVGIView::OnUpdateObjecteCap(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (objecte == CAP) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// OBJECTE -> CUB: Objecte Cub
void CEntornVGIView::OnObjecteCub()
{
	// TODO: Agregue aquí su código de controlador de comandos
	objecte = CUB;

	//	---- Entorn VGI: ATENCIÓ!!. Canviar l'escala per a centrar la vista (Ortogràfica)

	//  ---- Entorn VGI: ATENCIÓ!!. Modificar R per centrar la Vista a la mida de l'objecte (Perspectiva)

	// Entorn VGI: Activació el contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);

	netejaVAOList();											// Neteja Llista VAO.

	// Posar color objecte (col_obj) al vector de colors del VAO.
	SetColor4d(col_obj.r, col_obj.g, col_obj.b, col_obj.a);

	//Set_VAOList(GLUT_CUBE, loadglutSolidCube_VAO(1.0));	// Genera VAO de cub mida 1 i el guarda a la posició GLUT_CUBE.
	Set_VAOList(GLUT_CUBE, loadglutSolidCube_EBO(1.0));		// Genera EBO de cub mida 1 i el guarda a la posició GLUT_CUBE.

	// Entorn VGI: Desactivació del contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateObjecteCub(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (objecte == CUB) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// OBJECTE -> CUBRGB: Objecte Cub RGB
void CEntornVGIView::OnObjecteCubRGB()
{
	// TODO: Agregue aquí su código de controlador de comandos
	objecte = CUB_RGB;

	//	---- Entorn VGI: ATENCIÓ!!. Canviar l'escala per a centrar la vista (Ortogràfica)

	//  ---- Entorn VGI: ATENCIÓ!!. Modificar R per centrar la Vista a la mida de l'objecte (Perspectiva)

	// Entorn VGI: Activació el contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);

	netejaVAOList();						// Neteja Llista VAO.

	//Set_VAOList(GLUT_CUBE_RGB, loadglutSolidCubeRGB_VAO(1.0));	// Genera VAO de cub mida 1 i el guarda a la posició GLUT_CUBE_RGB.
	Set_VAOList(GLUT_CUBE_RGB, loadglutSolidCubeRGB_EBO(1.0));	// Genera EBO de cub mida 1 i el guarda a la posició GLUT_CUBE_RGB.

	// Entorn VGI: Desactivació del contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateObjecteCubRGB(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (objecte == CUB_RGB) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// OBJECTE -> ESFERA: Objecte Esfera
void CEntornVGIView::OnObjecteEsfera()
{
	// TODO: Agregue aquí su código de controlador de comandos
	objecte = ESFERA;

	//	---- Entorn VGI: ATENCIÓ!!. Canviar l'escala per a centrar la vista (Ortogràfica)

	//  ---- Entorn VGI: ATENCIÓ!!. Modificar R per centrar la Vista a la mida de l'objecte (Perspectiva)

	// Entorn VGI: Activació el contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);

	netejaVAOList();						// Neteja Llista VAO.

	// Posar color objecte (col_obj) al vector de colors del VAO.
	SetColor4d(col_obj.r, col_obj.g, col_obj.b, col_obj.a);

	//Set_VAOList(GLU_SPHERE, loadgluSphere_VAO(1.0, 30,30)); // // Genera VAO d'esfera radi 1 i el guarda a la posició GLUT_CUBE_RGB.
	Set_VAOList(GLU_SPHERE, loadgluSphere_EBO(1.0, 30, 30));

	// Entorn VGI: Desactivació del contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateObjecteEsfera(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (objecte == ESFERA) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}

// OBJECTE -> TETERA: Objecte Tetera
void CEntornVGIView::OnObjecteTetera()
{
	// TODO: Agregue aquí su código de controlador de comandos
	objecte = TETERA;

	//	---- Entorn VGI: ATENCIÓ!!. Canviar l'escala per a centrar la vista (Ortogràfica)

	//  ---- Entorn VGI: ATENCIÓ!!. Modificar R per centrar la Vista a la mida de l'objecte (Perspectiva)

	// Entorn VGI: Activació el contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);

	netejaVAOList();						// Neteja Llista VAO.

	// Posar color objecte (col_obj) al vector de colors del VAO.
	SetColor4d(col_obj.r, col_obj.g, col_obj.b, col_obj.a);

	//if (Get_VAOId(GLUT_TEAPOT) != 0) deleteVAOList(GLUT_TEAPOT);
	Set_VAOList(GLUT_TEAPOT, loadglutSolidTeapot_VAO()); //Genera VAO tetera mida 1 i el guarda a la posició GLUT_TEAPOT.

	// Entorn VGI: Desactivació del contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateObjecteTetera(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (objecte == TETERA) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}

// --------------- OBJECTES COMPLEXES

// OBJECTE -> ARC: Objecte Arc
void CEntornVGIView::OnObjecteArc()
{
	// TODO: Agregue aquí su código de controlador de comandos
	CColor color_Mar;
	color_Mar.r = 0.5;	color_Mar.g = 0.4; color_Mar.b = 0.9; color_Mar.a = 1.0;

	objecte = ARC;

	//	---- Entorn VGI: ATENCIÓ!!. Canviar l'escala per a centrar la vista (Ortogràfica)

	//  ---- Entorn VGI: ATENCIÓ!!. Modificar R per centrar la Vista a la mida de l'objecte (Perspectiva)

	// Entorn VGI: Activació el contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);

	// Càrrega dels VAO's per a construir objecte ARC
	netejaVAOList();						// Neteja Llista VAO.

	// Posar color objecte (col_obj) al vector de colors del VAO.
	SetColor4d(col_obj.r, col_obj.g, col_obj.b, col_obj.a);

	//if (Get_VAOId(GLUT_CUBE) != 0) deleteVAOList(GLUT_CUBE);
	Set_VAOList(GLUT_CUBE, loadglutSolidCube_EBO(1.0));		// Càrrega Cub de costat 1 com a EBO a la posició GLUT_CUBE.

	//if (Get_VAOId(GLU_SPHERE) != 0) deleteVAOList(GLU_SPHERE);
	Set_VAOList(GLU_SPHERE, loadgluSphere_EBO(0.5, 20, 20));	// Càrrega Esfera a la posició GLU_SPHERE.

	//if (Get_VAOId(GLUT_TEAPOT) != 0) deleteVAOList(GLUT_TEAPOT);
	Set_VAOList(GLUT_TEAPOT, loadglutSolidTeapot_VAO());		// Carrega Tetera a la posició GLUT_TEAPOT.

	//if (Get_VAOId(MAR_FRACTAL_VAO) != 0) deleteVAOList(MAR_FRACTAL_VAO);
	Set_VAOList(MAR_FRACTAL_VAO, loadSea_VAO(color_Mar));		// Carrega Mar a la posició MAR_FRACTAL_VAO.

	// Entorn VGI: Desactivació del contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateObjecteArc(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (objecte == ARC) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}

// OBJECTE -> CORBES -> BEZIER: Objecte Corba Bezier
void CEntornVGIView::OnCorbesBezier()
{
	// TODO: Agregue aquí su código de controlador de comandos

	nom = "";
	objecte = C_BEZIER;		sw_material[4] = true;

	// Entorn VGI: Obrir diàleg de lectura de fitxer (fitxers (*.crv)
	CFileDialog openSpline(TRUE, NULL, NULL,
		OFN_FILEMUSTEXIST | OFN_HIDEREADONLY,
		_T("SPL Files(*.crv)|*.crv|All Files (*.*)|*.*||"));;

	if (openSpline.DoModal() != IDOK)
		return;                 // stay with old data file
	else nom = openSpline.GetPathName();

	// Entorn VGI: Variable de tipus CString 'nom' conté el nom del fitxer seleccionat

	// Entorn VGI: Conversió de la variable CString nom a la variable char *nomfitx, 
	//		compatible amb  les funcions de càrrega de fitxers fractals
	char* nomfitx = CString2Char(nom);

	npts_T = llegir_ptsC(nomfitx);

	//	---- Entorn VGI: ATENCIÓ!!. Canviar l'escala per a centrar la vista (Ortogràfica)

	//  ---- Entorn VGI: ATENCIÓ!!. Modificar R per centrar la Vista a la mida de l'objecte (Perspectiva)

	// Entorn VGI: Activació el contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);

	// Càrrega dels VAO's per a construir la corba Bezier
	netejaVAOList();						// Neteja Llista VAO.

	// Posar color objecte (col_obj) al vector de colors del VAO.
	SetColor4d(col_obj.r, col_obj.g, col_obj.b, col_obj.a);

	// Definir Esfera EBO per a indicar punts de control de la corba
	Set_VAOList(GLU_SPHERE, loadgluSphere_EBO(5.0, 20, 20));	// Genera esfera i la guarda a la posició GLUT_CUBE.

	// Definir Corba Bezier com a VAO
		//Set_VAOList(CRV_BEZIER, load_Bezier_Curve_VAO(npts_T, PC_t, pas_CS, false)); // Genera corba i la guarda a la posició CRV_BEZIER.
	Set_VAOList(CRV_BEZIER, load_Bezier_Curve_EBO(npts_T, PC_t, pas_CS, false)); // Genera corba i la guarda a la posició CRV_BEZIER.

	// Entorn VGI: Desactivació del contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateCorbesBezier(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (objecte == C_BEZIER) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// OBJECTE -> CORBES -> LEMNISCATA: Objecte Corba Lemniscata
void CEntornVGIView::OnCorbesLemniscata()
{
	// TODO: Agregue aquí su código de controlador de comandos
	objecte = C_LEMNISCATA;		sw_material[4] = true;

	//	---- Entorn VGI: ATENCIÓ!!. Canviar l'escala per a centrar la vista (Ortogràfica)

	//  ---- Entorn VGI: ATENCIÓ!!. Modificar R per centrar la Vista a la mida de l'objecte (Perspectiva)

	// Entorn VGI: Activació el contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);

	// Càrrega dels VAO's per a construir la corba Bezier
	netejaVAOList();						// Neteja Llista VAO.

	// Posar color objecte (col_obj) al vector de colors del VAO.
	SetColor4d(col_obj.r, col_obj.g, col_obj.b, col_obj.a);

	// Definr Corba Lemniscata 3D com a VAO
		//Set_VAOList(CRV_LEMNISCATA3D, load_Lemniscata3D_VAO(800, pas_CS * 20.0)); // Genera corba i la guarda a la posició CRV_LEMNISCATA3D.
	Set_VAOList(CRV_LEMNISCATA3D, load_Lemniscata3D_EBO(800, pas_CS * 20.0)); // Genera corba i la guarda a la posició CRV_LEMNISCATA3D.

	// Entorn VGI: Desactivació del contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateCorbesLemniscata(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (objecte == C_LEMNISCATA) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// OBJECTE -> CORBES -> B-SPLINE: Objecte Corba B-Spline
void CEntornVGIView::OnCorbesBSpline()
{
	// TODO: Agregue aquí su código de controlador de comandos
	nom = "";
	objecte = C_BSPLINE;	sw_material[4] = true;

	// Entorn VGI: Obrir diàleg de lectura de fitxer (fitxers (*.crv)
	CFileDialog openSpline(TRUE, NULL, NULL,
		OFN_FILEMUSTEXIST | OFN_HIDEREADONLY,
		_T("CRV Files(*.crv)|*.crv|All Files (*.*)|*.*||"));;

	if (openSpline.DoModal() != IDOK)
		return;                 // stay with old data file
	else nom = openSpline.GetPathName();

	// Entorn VGI: Variable de tipus CString 'nom' conté el nom del fitxer seleccionat

	// Entorn VGI: Conversió de la variable CString nom a la variable char *nomfitx, 
	//		compatible amb  les funcions de càrrega de fitxers fractals
	char* nomfitx = CString2Char(nom);

	npts_T = llegir_ptsC(nomfitx);

	//	---- Entorn VGI: ATENCIÓ!!. Canviar l'escala per a centrar la vista (Ortogràfica)

	//  ---- Entorn VGI: ATENCIÓ!!. Modificar R per centrar la Vista a la mida de l'objecte (Perspectiva)

	// Entorn VGI: Activació el contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);

	// Càrrega dels VAO's per a construir la corba BSpline
	netejaVAOList();						// Neteja Llista VAO.

	// Posar color objecte (col_obj) al vector de colors del VAO.
	SetColor4d(col_obj.r, col_obj.g, col_obj.b, col_obj.a);

	// Definir Esfera EBO per a indicar punts de control de la corba
	Set_VAOList(GLU_SPHERE, loadgluSphere_EBO(5.0, 20, 20));	// Guarda (vaoId, vboId, nVertexs) a la posició GLUT_CUBE.

	// Definr Corba BSpline com a VAO
		//Set_VAOList(CRV_BSPLINE, load_BSpline_Curve_VAO(npts_T, PC_t, pas_CS)); // Genera corba i la guarda a la posició CRV_BSPLINE.
	Set_VAOList(CRV_BSPLINE, load_BSpline_Curve_EBO(npts_T, PC_t, pas_CS)); // Genera corba i la guarda a la posició CRV_BSPLINE.

	// Entorn VGI: Desactivació del contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateCorbesBSpline(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (objecte == C_BSPLINE) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// OBJECTE -> CORBES -> HERMITTE: Objecte Corba Hermitte
void CEntornVGIView::OnCorbesHermitte()
{
	// TODO: Agregue aquí su código de controlador de comandos
	nom = "";
	objecte = C_HERMITTE;	sw_material[4] = true;

	// Entorn VGI: Obrir diàleg de lectura de fitxer (fitxers (*.crv)
	CFileDialog openHermit(TRUE, NULL, NULL,
		OFN_FILEMUSTEXIST | OFN_HIDEREADONLY,
		_T("CRV Files(*.crv)|*.crv|All Files (*.*)|*.*||"));;

	if (openHermit.DoModal() != IDOK)
		return;                 // stay with old data file
	else nom = openHermit.GetPathName();

	// Entorn VGI: Variable de tipus CString 'nom' conté el nom del fitxer seleccionat

	// Entorn VGI: Conversió de la variable CString nom a la variable char *nomfitx, 
	//		compatible amb  les funcions de càrrega de fitxers fractals
	char* nomfitx = CString2Char(nom);

	npts_T = llegir_ptsC(nomfitx);

	//	---- Entorn VGI: ATENCIÓ!!. Canviar l'escala per a centrar la vista (Ortogràfica)

	//  ---- Entorn VGI: ATENCIÓ!!. Modificar R per centrar la Vista a la mida de l'objecte (Perspectiva)

	// Entorn VGI: Activació el contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);

	// Càrrega dels VAO's per a construir la corba BSpline
	netejaVAOList();						// Neteja Llista VAO.

	// Posar color objecte (col_obj) al vector de colors del VAO.
	SetColor4d(col_obj.r, col_obj.g, col_obj.b, col_obj.a);

	// Definir Esfera EBO per a indicar punts de control de la corba
	Set_VAOList(GLU_SPHERE, loadgluSphere_EBO(5.0, 20, 20));	// Guarda (vaoId, vboId, nVertexs) a la posició GLUT_CUBE.

	// Definir Corba HERMITTE com a VAO o EBO
		//Set_VAOList(CRV_HERMITTE, load_Hermitte_Curve_VAO(npts_T, PC_t, pas_CS)); // Genera corba i la guarda a la posició CRV_HERMITTE.
	Set_VAOList(CRV_HERMITTE, load_Hermitte_Curve_EBO(npts_T, PC_t, pas_CS));	// Genera corba i la guarda a la posició CRV_HERMITTE.

	// Entorn VGI: Desactivació del contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateCorbesHermitte(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (objecte == C_HERMITTE) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// OBJECTE -> CORBES -> CATMULL-ROM: Objecte Corba Catmull-Rom
void CEntornVGIView::OnCorbesCatmullRom()
{
	// TODO: Agregue aquí su código de controlador de comandos
	nom = "";
	objecte = C_CATMULL_ROM;	sw_material[4] = true;

	// Entorn VGI: Obrir diàleg de lectura de fitxer (fitxers (*.crv)
	CFileDialog openHermit(TRUE, NULL, NULL,
		OFN_FILEMUSTEXIST | OFN_HIDEREADONLY,
		_T("CRV Files(*.crv)|*.crv|All Files (*.*)|*.*||"));;

	if (openHermit.DoModal() != IDOK)
		return;                 // stay with old data file
	else nom = openHermit.GetPathName();

	// Entorn VGI: Variable de tipus CString 'nom' conté el nom del fitxer seleccionat

	// Entorn VGI: Conversió de la variable CString nom a la variable char *nomfitx, 
	//		compatible amb  les funcions de càrrega de fitxers fractals
	char* nomfitx = CString2Char(nom);

	npts_T = llegir_ptsC(nomfitx);

	//	---- Entorn VGI: ATENCIÓ!!. Canviar l'escala per a centrar la vista (Ortogràfica)

	//  ---- Entorn VGI: ATENCIÓ!!. Modificar R per centrar la Vista a la mida de l'objecte (Perspectiva)

	// Entorn VGI: Activació el contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);

	// Càrrega dels VAO's per a construir la corba BSpline
	netejaVAOList();						// Neteja Llista VAO.

	// Posar color objecte (col_obj) al vector de colors del VAO.
	SetColor4d(col_obj.r, col_obj.g, col_obj.b, col_obj.a);

	// Definir Esfera EBO per a indicar punts de control de la corba
	Set_VAOList(GLU_SPHERE, loadgluSphere_EBO(5.0, 20, 20));	// Guarda (vaoId, vboId, nVertexs) a la posició GLUT_CUBE.

	// Definir Corba CATMULL ROM com a VAO o EBO
		//Set_VAOList(CRV_CATMULL_ROM, load_CatmullRom_Curve_VAO(npts_T, PC_t, pas_CS)); // Genera corba i la guarda a la posició CRV_CATMULL_ROM.
	Set_VAOList(CRV_CATMULL_ROM, load_CatmullRom_Curve_EBO(npts_T, PC_t, pas_CS));	// Genera corba i la guarda a la posició CRV_CATMULL_ROM.

	// Entorn VGI: Desactivació del contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateCorbesCatmullRom(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (objecte == C_CATMULL_ROM) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// OBJECTE -> CORBES -> LEMNISCATA: Activar Punts de Control per a corbes Bezier, B-Spline, Hermitte o Catmull-Rom
void CEntornVGIView::OnCorbesPuntsControl()
{
	// TODO: Agregue aquí su código de controlador de comandos
	sw_Punts_Control = !sw_Punts_Control;

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateCorbesPuntsControl(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (sw_Punts_Control) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}

void CEntornVGIView::OnCorbesTriedreFrenet()
{
	// TODO: Agregue aquí su código de controlador de comandos
	dibuixa_TriedreFrenet = !dibuixa_TriedreFrenet;

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateCorbesTriedreFrenet(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (dibuixa_TriedreFrenet) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// OBJECTE -> MATRIU PRIMITIVES: Objecte Matriu Primitives
void CEntornVGIView::OnObjecteMatriuPrimitives()
{
	// TODO: Agregue aquí su código de controlador de comandos
	objecte = MATRIUP;

	//	---- Entorn VGI: ATENCIÓ!!. Canviar l'escala per a centrar la vista (Ortogràfica)

	//  ---- Entorn VGI: ATENCIÓ!!. Modificar R per centrar la Vista a la mida de l'objecte (Perspectiva)

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateObjecteMatriuPrimitives(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (objecte == MATRIUP) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// OBJECTE -> MATRIU PRIMITIVES VAO: Objecte Matriu Primitives amb VAO
void CEntornVGIView::OnObjecteMatriuPrimitivesVAO()
{
	// TODO: Agregue aquí su código de controlador de comandos
	objecte = MATRIUP_VAO;

	//	---- Entorn VGI: ATENCIÓ!!. Canviar l'escala per a centrar la vista (Ortogràfica)

	//  ---- Entorn VGI: ATENCIÓ!!. Modificar R per centrar la Vista a la mida de l'objecte (Perspectiva)

	// Entorn VGI: Activació el contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);

	// Càrrega dels VAO's per a construir objecte ARC
	netejaVAOList();						// Neteja Llista VAO.

	// Posar color objecte (col_obj) al vector de colors del VAO.
	SetColor4d(col_obj.r, col_obj.g, col_obj.b, col_obj.a);

	//if (Get_VAOId(GLUT_CUBE) != 0) deleteVAOList(GLUT_CUBE);
	Set_VAOList(GLUT_CUBE, loadglutSolidCube_EBO(1.0f));

	//if (Get_VAOId(GLUT_TORUS) != 0)deleteVAOList(GLUT_TORUS);
	Set_VAOList(GLUT_TORUS, loadglutSolidTorus_EBO(2.0, 3.0, 20, 20));

	//if (Get_VAOId(GLUT_SPHERE) != 0) deleteVAOList(GLU_SPHERE);
	Set_VAOList(GLU_SPHERE, loadgluSphere_EBO(1.0, 20, 20));

	// Entorn VGI: Desactivació del contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateObjecteMatriuPrimitivesVAO(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (objecte == MATRIUP_VAO) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}



// OBJECTE -> TIE: Objecte TIE (Nau Star Wars)
void CEntornVGIView::OnObjecteTie()
{
	// TODO: Agregue aquí su código de controlador de comandos
	objecte = TIE;

	//	---- Entorn VGI: ATENCIÓ!!. Canviar l'escala per a centrar la vista (Ortogràfica)

	//  ---- Entorn VGI: ATENCIÓ!!. Modificar R per centrar la Vista a la mida de l'objecte (Perspectiva)

	// Entorn VGI: Activació el contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);

	// Càrrega dels VAO's per a construir objecte TIE
	netejaVAOList();						// Neteja Llista VAO.

	// Posar color objecte (col_obj) al vector de colors del VAO.
	SetColor4d(col_obj.r, col_obj.g, col_obj.b, col_obj.a);

	//if (Get_VAOId(GLU_CYLINDER) != 0) deleteVAOList(GLU_CYLINDER);
	Set_VAOList(GLUT_CYLINDER, loadgluCylinder_EBO(5.0f, 5.0f, 0.5f, 6, 1));// Càrrega cilindre com a VAO.

	//if (Get_VAOId(GLU_DISK) != 0)deleteVAOList(GLU_DISK);
	Set_VAOList(GLU_DISK, loadgluDisk_EBO(0.0f, 5.0f, 6, 1));	// Càrrega disc com a VAO

	//if (Get_VAOId(GLU_SPHERE) != 0)deleteVAOList(GLU_SPHERE);
	Set_VAOList(GLU_SPHERE, loadgluSphere_EBO(10.0f, 80, 80));	// Càrrega disc com a VAO

	//if (Get_VAOId(GLUT_USER1) != 0)deleteVAOList(GLUT_USER1);
	Set_VAOList(GLUT_USER1, loadgluCylinder_EBO(5.0f, 5.0f, 2.0f, 6, 1)); // Càrrega cilindre com a VAO

	//if (Get_VAOId(GLUT_CUBE) != 0)deleteVAOList(GLUT_CUBE);
	Set_VAOList(GLUT_CUBE, loadglutSolidCube_EBO(1.0));			// Càrrega cub com a EBO

	//if (Get_VAOId(GLUT_TORUS) != 0)deleteVAOList(GLUT_TORUS);
	Set_VAOList(GLUT_TORUS, loadglutSolidTorus_EBO(1.0, 5.0, 20, 20));

	//if (Get_VAOId(GLUT_USER2) != 0)deleteVAOList(GLUT_USER2);	
	Set_VAOList(GLUT_USER2, loadgluCylinder_EBO(1.0f, 0.5f, 5.0f, 60, 1)); // Càrrega cilindre com a VAO

	//if (Get_VAOId(GLUT_USER3) != 0)deleteVAOList(GLUT_USER3);
	Set_VAOList(GLUT_USER3, loadgluCylinder_EBO(0.35f, 0.35f, 5.0f, 80, 1)); // Càrrega cilindre com a VAO

	//if (Get_VAOId(GLUT_USER4) != 0)deleteVAOList(GLUT_USER4);
	Set_VAOList(GLUT_USER4, loadgluCylinder_EBO(4.0f, 2.0f, 10.25f, 40, 1)); // Càrrega cilindre com a VAO

	//if (Get_VAOId(GLUT_USER5) != 0) deleteVAOList(GLUT_USER5);
	Set_VAOList(GLUT_USER5, loadgluCylinder_EBO(1.5f, 4.5f, 2.0f, 8, 1)); // Càrrega cilindre com a VAO

	//if (Get_VAOId(GLUT_USER6) != 0) deleteVAOList(GLUT_USER6);
	Set_VAOList(GLUT_USER6, loadgluDisk_EBO(0.0f, 1.5f, 8, 1)); // Càrrega disk com a VAO

	// Entorn VGI: Desactivació del contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateObjecteTie(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (objecte == TIE) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}



/* ------------------------------------------------------------------------- */
/*					8. TRANSFORMA											 */
/* ------------------------------------------------------------------------- */


// TRANSFORMA -> TRASLACIÓ
void CEntornVGIView::OnTransformaTraslacio()
{
	// TODO: Agregue aquí su código de controlador de comandos
	trasl = !trasl;
	rota = false;
	if (trasl) escal = true;
	transf = trasl || rota || escal;

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateTransformaTraslacio(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (trasl) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}

// OnTransformaOrigenTraslacio(): Restaura valors inicials Traslació
void CEntornVGIView::OnTransformaOrigenTraslacio()
{
	// TODO: Agregue aquí su código de controlador de comandos
	if (trasl)
	{
		fact_Tras = 1;
		TG.VTras.x = 0.0;	TG.VTras.y = 0.0;	TG.VTras.z = 0;
	}

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}


// TRANSFORMA -> ROTACIÓ
void CEntornVGIView::OnTransformaRotacio()
{
	// TODO: Agregue aquí su código de controlador de comandos
	rota = !rota;
	trasl = false;
	if (rota) escal = true;
	transf = trasl || rota || escal;

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateTransformaRotacio(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (rota) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}

// OnTransformaOrigenRotacio(): Restaura valors inicials Rotació
void CEntornVGIView::OnTransformaOrigenRotacio()
{
	// TODO: Agregue aquí su código de controlador de comandos
	if (rota)
	{
		fact_Rota = 90;
		TG.VRota.x = 0;		TG.VRota.y = 0;		TG.VRota.z = 0;
	}

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}


// TRANSFORMA -> ESCALAT
void CEntornVGIView::OnTransformaEscalat()
{
	// TODO: Agregue aquí su código de controlador de comandos
	if ((!rota) && (!trasl)) escal = !escal;
	transf = trasl || rota || escal;

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateTransformaEscalat(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (escal) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}

// OnTransformaOrigenEscalat(): Restaura valors inicials Escalat
void CEntornVGIView::OnTransformaOrigenEscalat()
{
	// TODO: Agregue aquí su código de controlador de comandos
	if (escal) { TG.VScal.x = 1;	TG.VScal.y = 1;	TG.VScal.z = 1; }

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}


// TRANSFORMA -> MOBIL EIX X?
void CEntornVGIView::OnTransformaMobilX()
{
	// TODO: Agregue aquí su código de controlador de comandos
	if (transf)
	{
		transX = !transX;
		if (transX) {
			mobil = false;	zzoom = false;
			pan = false;	//navega = false;
		}
		else if ((!transY) && (!transZ)) {
			mobil = true;
			zzoom = true;
		}
	}

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateTransformaMobilX(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (transX) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// TRANSFORMA -> MOBIL EIX Y?
void CEntornVGIView::OnTransformaMobilY()
{
	// TODO: Agregue aquí su código de controlador de comandos
	if (transf)
	{
		transY = !transY;
		if (transY) {
			mobil = false;	zzoom = false;
			pan = false;	//navega = false;
		}
		else if ((!transX) && (!transZ)) {
			mobil = true;
			zzoom = true;
		}
	}

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateTransformaMobilY(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (transY) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}

// TRANSFORMA -> MOBIL EIX Z?
void CEntornVGIView::OnTransformaMobilZ()
{
	// TODO: Agregue aquí su código de controlador de comandos
	if (transf)
	{
		transZ = !transZ;
		if (transZ) {
			mobil = false;	zzoom = false;
			pan = false;	//navega = false;
		}
		else if ((!transX) && (!transY)) {
			mobil = true;
			zzoom = true;
		}
	}

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateTransformaMobilZ(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (transZ) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


/* ------------------------------------------------------------------------- */
/*					9. OCULTACIONS											 */
/* ------------------------------------------------------------------------- */


// OCULTACIONS -> FRONT FACES?
void CEntornVGIView::OnOcultacionsFrontFaces()
{
	// TODO: Agregue aquí su código de controlador de comandos
	front_faces = !front_faces;

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateOcultacionsFrontFaces(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (front_faces) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}

// OCULTACIONS -> TEST VISIBILITAT?: Test de Visibilitat (Back Cull Face) - Opció Booleana.
void CEntornVGIView::OnOcultacionsTestVisibilitat()
{
	// TODO: Agregue aquí su código de controlador de comandos
	test_vis = !test_vis;

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateOcultacionsTestVisibilitat(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (test_vis) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// OCULTACIONS -> ZBUFFER?: Algorisme Z-Buffer - Opció Booleana.
void CEntornVGIView::OnOcultacionsZBuffer()
{
	// TODO: Agregue aquí su código de controlador de comandos
	oculta = !oculta;

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateOcultacionsZBuffer(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (oculta) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


/* ------------------------------------------------------------------------- */
/*					10. IL.LUMINACIÓ								     	 */
/* ------------------------------------------------------------------------- */


// IL.LUMINACIO -> LLUM FIXE?: Font de llum fixe? (opció booleana).
void CEntornVGIView::OnIluminacioLlumFixe()
{
	// TODO: Agregue aquí su código de controlador de comandos
	ifixe = !ifixe;

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateIluminacioLlumFixe(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (ifixe) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// IL.LUMINACIO -> CARES FRONT i BACK?: Mantenir iluminades les Cares Front i Back
void CEntornVGIView::OnIluminacioCaresFrontBack()
{
	// TODO: Agregue aquí su código de controlador de comandos
	ilum2sides = !ilum2sides;

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateIluminacioCaresFrontBack(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (ilum2sides) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// IL.LUMINACIO -> PUNTS
void CEntornVGIView::OnIluminacioPunts()
{
	// TODO: Agregue aquí su código de controlador de comandos
	ilumina = PUNTS;
	test_vis = false;		oculta = false;

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateIluminacioPunts(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (ilumina == PUNTS) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// IL.LUMINACIO -> FILFERROS
void CEntornVGIView::OnIluminacioFilferros()
{
	// TODO: Agregue aquí su código de controlador de comandos
	ilumina = FILFERROS;
	test_vis = false;		oculta = false;

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateIluminacioFilferros(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (ilumina == FILFERROS) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// IL.LUMINACIO -> PLANA
void CEntornVGIView::OnIluminacioPlana()
{
	// TODO: Agregue aquí su código de controlador de comandos
	ilumina = PLANA;
	test_vis = false;		oculta = true;

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateIluminacioPlana(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (ilumina == PLANA) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// IL.LUMINACIO -> SUAU
void CEntornVGIView::OnIluminacioSuau()
{
	// TODO: Agregue aquí su código de controlador de comandos
	ilumina = SUAU;
	test_vis = false;		oculta = true;

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateIluminacioSuau(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (ilumina == SUAU) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}

// IL.LUMINACIÓ->REFLECTIVITAT -> MATERIAL / COLOR: Activació i desactivació de la reflectivitat pròpia del material com a color.
void CEntornVGIView::OnMaterialMaterialColor()
{
	// TODO: Agregue aquí su código de controlador de comandos
	sw_material[4] = !sw_material[4];
	sw_il = true;

	// Entorn VGI: Activació del contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);
	// Pas màscara llums
	glUniform1i(glGetUniformLocation(shader_programID, "sw_material"), sw_material[4]);
	// Entorn VGI: Desactivació del contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateMaterialMaterialColor(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (sw_material[4])	pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}

// ILUMINACIÓ->REFLECTITAT MATERIAL -> EMISSIÓ: Activació i desactivació de la reflectivitat pròpia del material.
void CEntornVGIView::OnMaterialEmissio()
{
	// TODO: Agregue aquí su código de controlador de comandos
	sw_material[0] = !sw_material[0];

	// Entorn VGI: Activació del contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);
	// Pas màscara llums
	glUniform1i(glGetUniformLocation(shader_programID, "sw_intensity[0]"), sw_material[0]);
	// Entorn VGI: Desactivació del contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateMaterialEmissio(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (sw_material[0])	pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// IL.LUMINACIÓ->REFLECTIVITAT MATERIAL -> AMBIENT: Activació i desactivació de la reflectivitat ambient del material.
void CEntornVGIView::OnMaterialAmbient()
{
	// TODO: Agregue aquí su código de controlador de comandos
	sw_material[1] = !sw_material[1];

	// Entorn VGI: Activació del contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);
	// Pas màscara llums
	glUniform1i(glGetUniformLocation(shader_programID, "sw_intensity[1]"), sw_material[1]);
	// Entorn VGI: Desactivació del contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateMaterialAmbient(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (sw_material[1])	pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}

void CEntornVGIView::OnMaterialDifusa()
{
	// TODO: Agregue aquí su código de controlador de comandos
	sw_material[2] = !sw_material[2];

	// Entorn VGI: Activació del contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);
	// Pas màscara llums
	glUniform1i(glGetUniformLocation(shader_programID, "sw_intensity[2]"), sw_material[2]);
	// Entorn VGI: Desactivació del contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}


// IL.LUMINACIÓ->REFLECTIVITAT MATERIAL -> DIFUSA: Activació i desactivació de la reflectivitat difusa del material.
void CEntornVGIView::OnUpdateMaterialDifusa(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (sw_material[2])	pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}

void CEntornVGIView::OnMaterialEspecular()
{
	// TODO: Agregue aquí su código de controlador de comandos
	sw_material[3] = !sw_material[3];

	// Entorn VGI: Activació del contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);
	// Pas màscara llums
	glUniform1i(glGetUniformLocation(shader_programID, "sw_intensity[3]"), sw_material[3]);
	// Entorn VGI: Desactivació del contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}


// IL.LUMINACIÓ->REFLECTIVITAT MATERIAL -> ESPECULAR: Activació i desactivació de la reflectivitat especular del material.
void CEntornVGIView::OnUpdateMaterialEspecular(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (sw_material[3])	pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}

void CEntornVGIView::OnIluminacioTextures()
{
	// TODO: Agregue aquí su código de controlador de comandos
	textura = !textura;

	// Entorn VGI: Activació del contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);

	//	Pas de textura al shader
	glUniform1i(glGetUniformLocation(shader_programID, "texture"), textura);

	// Entorn VGI: Desactivació del contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);

}

// IL.LUMINACIÓ -> TEXTURES?: Activació (TRUE) o desactivació (FALSE) de textures.
void CEntornVGIView::OnUpdateIluminacioTextures(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (textura) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}

// --------------- TEXTURES PREDEFINIDES:
// ILUMINACIO -> TEXTURA Fusta
// ILUMINACIO -> TEXTURA Marbre
// ILUMINACIO -> TEXTURA Metall


// IL.LUMINACIÓ -> TEXTURA: Càrrega fitxer textura per llibreria SOIL
void CEntornVGIView::OnTexturaImatgeSOIL()
{
	// TODO: Agregue aquí su código de controlador de comandos
		//GLboolean err;

	// TODO: Agregue aquí su código de controlador de comandos
	CString nomf;
	t_textura = TEXTURA_FITXERIMA;		tFlag_invert_Y = true;
	textura = true;

	// Obrir diàleg de lectura de fitxer
	CFileDialog openTextur(TRUE, NULL, NULL,
		OFN_FILEMUSTEXIST | OFN_HIDEREADONLY,
		_T("JPG Files(*.jpg)|*.jpg|PNG Files(*.png)|*.png|BMP Files (*.bmp)|*bmp|All Files (*.*)|*.*||"));;

	if (openTextur.DoModal() != IDOK)	return;                 // stay with old data file
	else nomf = openTextur.GetPathName();

	// Conversió de la variable CString nom a la variable char *nomfitx, 
	//		compatible amb  les funcions de càrrega de fitxers textura
	char* nomfitx = CString2Char(nomf);

	// Entorn VGI: Activació el contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);

	// Entorn VGI: Eliminar buffers de textures previs del vector texturesID[].
	for (int i = 0; i < NUM_MAX_TEXTURES; i++) {
		if (texturesID[i]) {
			//err = glIsTexture(texturesID[i]);
			glDeleteTextures(1, &texturesID[i]);
			//err = glIsTexture(texturesID[i]);
			texturesID[i] = 0;
		}
	}

	// EntornVGI: Carregar fitxer textura i definir buffer de textura.Identificador guardat a texturesID[0].
	texturesID[0] = loadIMA_SOIL(nomfitx);

	//	Pas de textura al shader
	glUniform1i(glGetUniformLocation(shader_programID, "texture0"), GLint(0));
	glUniform1i(glGetUniformLocation(shader_programID, "flag_invert_y"), tFlag_invert_Y);

	// Desactivació contexte OpenGL: Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateTexturaImatgeSOIL(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (t_textura == TEXTURA_FITXERIMA) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// ILUMINACIÓ -> FLAG_INVERT_Y?: Inversió coordenada t de textura (1-cty) per a textures SOIL (TRUE) 
//			o no (FALSE)
void CEntornVGIView::OnTexturaFlagInvertY()
{
	// TODO: Agregue aquí su código de controlador de comandos
	if (textura) tFlag_invert_Y = !tFlag_invert_Y;

	// Entorn VGI: Activació el contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);

	//	Pas de paràmetres textura al shader
	glUniform1i(glGetUniformLocation(shader_programID, "flag_invert_y"), tFlag_invert_Y);

	// Desactivació contexte OpenGL: Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	// Crida a OnPaint() per redibuixar
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateTexturaFlagInvertY(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (tFlag_invert_Y) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


/* ------------------------------------------------------------------------- */
/*					11. LLUMS												 */
/* ------------------------------------------------------------------------- */

// LLUMS -> LLUM AMBIENT?: Activació / Desactivació llum ambient 
void CEntornVGIView::OnLlumsLlumAmbient()
{
	// TODO: Agregue aquí su código de controlador de comandos
	llum_ambient = !llum_ambient;
	sw_il = true;

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateLlumsLlumAmbient(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (llum_ambient) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}

// LLUMS -> LLUM #0?: Activació / Desactivació llum 0 (GL_LIGHT0)
void CEntornVGIView::OnLlumsLlum0()
{
	// TODO: Agregue aquí su código de controlador de comandos
	llumGL[0].encesa = !llumGL[0].encesa;
	sw_il = true;

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateLlumsLlum0(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (llumGL[0].encesa) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// LLUMS -> LLUM #1?: Activació / Desactivació llum 1 (GL_LIGHT1)
void CEntornVGIView::OnLlumsLlum1()
{
	// TODO: Agregue aquí su código de controlador de comandos
	llumGL[1].encesa = !llumGL[1].encesa;
	sw_il = true;

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateLlumsLlum1(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (llumGL[1].encesa) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// LLUMS -> LLUM #2?: Activació / Desactivació llum 2 (GL_LIGHT2)
void CEntornVGIView::OnLlumsLlum2()
{
	// TODO: Agregue aquí su código de controlador de comandos
	llumGL[2].encesa = !llumGL[2].encesa;
	sw_il = true;

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateLlumsLlum2(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (llumGL[2].encesa) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// LLUMS -> LLUM #3?: Activació / Desactivació llum 3 (GL_LIGHT3)
void CEntornVGIView::OnLlumsLlum3()
{
	// TODO: Agregue aquí su código de controlador de comandos
	llumGL[3].encesa = !llumGL[3].encesa;
	sw_il = true;

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateLlumsLlum3(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (llumGL[3].encesa) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// LLUMS -> LLUM #4?: Activació / Desactivació llum 4 (GL_LIGHT4)
void CEntornVGIView::OnLlumsLlum4()
{
	// TODO: Agregue aquí su código de controlador de comandos
	llumGL[4].encesa = !llumGL[4].encesa;
	sw_il = true;

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateLlumsLlum4(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (llumGL[4].encesa) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// LLUMS -> LLUM #5?: Activació / Desactivació llum 5 (GL_LIGHT5)
void CEntornVGIView::OnLlumsLlum5()
{
	// TODO: Agregue aquí su código de controlador de comandos
	llumGL[5].encesa = !llumGL[5].encesa;
	sw_il = true;

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateLlumsLlum5(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (llumGL[5].encesa) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// LLUMS -> LLUM #6?: Activació / Desactivació llum 6 (GL_LIGHT6)
void CEntornVGIView::OnLlumsLlum6()
{
	// TODO: Agregue aquí su código de controlador de comandos
	llumGL[6].encesa = !llumGL[6].encesa;
	sw_il = true;

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateLlumsLlum6(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (llumGL[6].encesa) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// LLUMS -> LLUM #7?: Activació / Desactivació llum 7 (GL_LIGHT7)
void CEntornVGIView::OnLlumsLlum7()
{
	// TODO: Agregue aquí su código de controlador de comandos
	llumGL[7].encesa = !llumGL[7].encesa;
	sw_il = true;

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateLlumsLlum7(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (llumGL[7].encesa) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


/* ------------------------------------------------------------------------- */
/*					12. SHADERS												 */
/* ------------------------------------------------------------------------- */



// SHADERS -> FLAT: Càrrega i activació shader flat.vert, flat.frag
void CEntornVGIView::OnShadersFlat()
{
	// TODO: Agregue aquí su código de controlador de comandos
	shader = FLAT_SHADER;	ilumina = SUAU;
	test_vis = false;		oculta = true;

	// Entorn VGI: Activació del contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);

	// Elimina shader anterior
	shaderLighting.DeleteProgram();
	// Càrrega Flat shader
	shader_programID = shaderLighting.loadFileShaders(".\\shaders\\flat_shdrML.vert", ".\\shaders\\flat_shdrML.frag");

	// Entorn VGI: Desactivació del contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateShadersFlat(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (shader == FLAT_SHADER) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// SHADERS -> GOURAUD: Càrrega i activació shader gouraud.vert, gouraud.frag
void CEntornVGIView::OnShadersGouraud()
{
	// TODO: Agregue aquí su código de controlador de comandos
	shader = GOURAUD_SHADER;	ilumina = SUAU;
	test_vis = false;			oculta = true;

	// Entorn VGI: Activació del contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);

	// Elimina shader anterior
	shaderLighting.DeleteProgram();
	// Càrrega Gouraud shader 
	shader_programID = shaderLighting.loadFileShaders(".\\shaders\\gouraud_shdrML.vert", ".\\shaders\\gouraud_shdrML.frag");

	// Entorn VGI: Desactivació del contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateShadersGouraud(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (shader == GOURAUD_SHADER) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// SHADERS -> PHONG: Càrrega i activació shader phong.vert, phong.frag
void CEntornVGIView::OnShadersPhong()
{
	// TODO: Agregue aquí su código de controlador de comandos
	shader = PHONG_SHADER;	ilumina = SUAU;
	test_vis = false;		oculta = true;

	// Entorn VGI: Activació del contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);

	// Elimina shader anterior
	shaderLighting.DeleteProgram();
	// Càrrega Phong Shader
	shader_programID = shaderLighting.loadFileShaders(".\\shaders\\phong_shdrML.vert", ".\\shaders\\phong_shdrML.frag");

	// Entorn VGI: Desactivació del contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateShadersPhong(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (shader == PHONG_SHADER) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// SHADERS -> CARREGAR FITXERS SHADER: Càrrega i activació shaders especificant fitxers shader .vert i .frag
void CEntornVGIView::OnShadersLoadFiles()
{
	// TODO: Agregue aquí su código de controlador de comandos
	CString nomVert, nomFrag;

	shader = FILE_SHADER;	ilumina = SUAU;
	test_vis = false;		oculta = true;

	// Càrrega fitxer VERT
	// Entorn VGI: Obrir diàleg de lectura de fitxer (fitxers (*.VERT)
	CFileDialog openVert(TRUE, NULL, NULL,
		OFN_FILEMUSTEXIST | OFN_HIDEREADONLY,
		_T("VERT Files(*.vert)|*.vert|All Files (*.*)|*.*||"));;

	if (openVert.DoModal() != IDOK)
		return;                 // stay with old data file
	else nomVert = openVert.GetPathName();
	// Entorn VGI: Variable de tipus CString 'nomVert' conté el nom del fitxer seleccionat

	// Entorn VGI: Conversió de la variable CString nom a la variable char *nomfitx, 
	//		compatible amb  les funcions de càrrega de fitxers fractals
	//	char *nomfitxV = CString2Char(nomVert);

	// Conversió CString nomFrag a--> std::string nomFragS
	std::string nomVertS = CString2String(nomVert);

	// Càrrega fitxer FRAG
	// Entorn VGI: Obrir diàleg de lectura de fitxer (fitxers (*.VERT)
	CFileDialog openFrag(TRUE, NULL, NULL,
		OFN_FILEMUSTEXIST | OFN_HIDEREADONLY,
		_T("FRAG Files(*.frag)|*.frag|All Files (*.*)|*.*||"));;

	if (openFrag.DoModal() != IDOK)
		return;                 // stay with old data file
	else nomFrag = openFrag.GetPathName();
	// Entorn VGI: Variable de tipus CString 'nomFrag' conté el nom del fitxer seleccionat

	// Entorn VGI: Conversió de la variable CString nom a la variable char *nomfitx, 
	//		compatible amb  les funcions de càrrega de fitxers fractals
	char* nomFragS = CString2Char(nomFrag);

	// Conversió CString nomFrag a--> std::string nomFragS
		//std::string nomFragS = CString2String(nomFrag);

	// Entorn VGI: Activació del contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);

	GLuint newShaderID = 0;
	// Elimina shader anterior
	shaderLighting.DeleteProgram();
	newShaderID = shaderLighting.loadFileShaders(nomVertS, nomFragS);
	// Càrrega shaders dels fitxers
	if (!newShaderID) AfxMessageBox(_T("GLSL_Error. Fitxers .vert o .frag amb errors"));
	else shader_programID = newShaderID;

	// Entorn VGI: Desactivació del contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateShadersLoadFiles(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (shader == FILE_SHADER) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// SHADERS -> CARREGAR BINARY PROGRAM: Càrrega i activació fitxer Binary Program (.bin) ja compilat
void CEntornVGIView::OnShadersPBinaryRead()
{
	// TODO: Agregue aquí su código de controlador de comandos
	CString nomPBinary;
	FILE* fd;

	shader = PROG_BINARY_SHADER;		ilumina = SUAU;
	test_vis = false;					oculta = true;

	// Càrrega fitxer .BIN
	// Entorn VGI: Obrir diàleg de lectura de fitxer (fitxers (*.bin)
	CFileDialog openVert(TRUE, NULL, NULL,
		OFN_FILEMUSTEXIST | OFN_HIDEREADONLY,
		_T("BIN Files(*.bin)|*.bin|All Files (*.*)|*.*||"));;

	if (openVert.DoModal() != IDOK)
		return;                 // stay with old data file
	else nomPBinary = openVert.GetPathName();
	// Entorn VGI: Variable de tipus CString 'nomPBinary' conté el nom del fitxer seleccionat

	// Entorn VGI: Conversió de la variable CString nom a la variable char *nomfitx, 
	//		compatible amb  les funcions de càrrega de fitxers fractals
	char* nomFitxerPB = CString2Char(nomPBinary);

	// Entorn VGI: To read de Shader Program from a file and install it
	GLint filelength = 0;
	GLenum format = 0;

	/* Retrieve the binary code per a obtenir valor variable format
		std::vector<GLubyte> buff(filelength);
		GLint longitut = 0;
		glGetProgramBinary(shader_programID, longitut, NULL, &format, buff.data());
	*/

	// Entorn VGI: Read from a binary file
	FILE* sb;
	sb = fopen(nomFitxerPB, "rb");
	if (!sb) {
		AfxMessageBox(_T("GLSL_Error. Unable to open file"));
		return;
	}

	// Get file length
	fseek(sb, 0, SEEK_END);
	filelength = ftell(sb);
	fseek(sb, 0, SEEK_SET);

	std::vector<GLubyte> buffer(filelength + 1); // Allocatem buffer amb mida de Binary Program
	fclose(sb);

	sb = fopen(nomFitxerPB, "rb");
	fread(buffer.data(), filelength, 1, sb);
	fclose(sb);

	// Entorn VGI: Activació del contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);

	// Install shader binary
	GLint formats = 0;
	glGetIntegerv(GL_NUM_PROGRAM_BINARY_FORMATS, &formats);

	GLuint shader_BinProgramID = glCreateProgram();
	glProgramBinary(shader_BinProgramID, formats, buffer.data(), filelength);

	//glLinkProgram(shader_BinProgramID); // Linkedició del program.
// Check for success/failure
	GLint status;
	glGetProgramiv(shader_BinProgramID, GL_LINK_STATUS, &status);
	if (status == GL_FALSE) {
		// Llista error de linkedició del Shader Program
		GLint maxLength = 0;

		glGetProgramiv(shader_BinProgramID, GL_INFO_LOG_LENGTH, &maxLength);
		// The maxLength includes the NULL character
		std::vector<GLchar> errorLog(maxLength);
		glGetProgramInfoLog(shader_BinProgramID, maxLength, &maxLength, &errorLog[0]);

		AfxMessageBox(_T("Error Linkedicio Shader Binary Program"));
		//fprintf(stderr, "%s \n", "Error Linkedicio Shader Program");

		// Volcar missatges error a fitxer GLSL_Error.LINK
		if ((fd = fopen("GLSL_Error.LINK", "w")) == NULL)
		{
			AfxMessageBox(_T("GLSL_Error.LINK was not opened"));
			//fprintf(stderr, "%s \n", "GLSL_Error.LINK was not opened");
		}
		for (int i = 0; i <= maxLength; i = i++) fprintf(fd, "%c", errorLog[i]);
		fclose(fd);
		glDeleteProgram(shader_BinProgramID);		// Don't leak the program.
	}
	else {
		//shaderLighting.DeleteProgram();	// Eliminar shader anterior
		shader_programID = shader_BinProgramID; // Assignar nou Binary Program com l'actual.
		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		glUseProgram(shader_programID);			// Activa shader llegit.
	}

	// Entorn VGI: Desactivació del contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	// Crida a OnPaint() per redibuixar l'escena
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnUpdateShadersPBinaryRead(CCmdUI* pCmdUI)
{
	// TODO: Agregue aquí su código de controlador de IU para actualización de comandos
	if (shader == PROG_BINARY_SHADER) pCmdUI->SetCheck(1);
	else pCmdUI->SetCheck(0);
}


// SHADERS -> CARREGAR BINARY PROGRAM: Guardar Binary Program actual en fitxer (.bin)
void CEntornVGIView::OnShadersPBinaryWrite()
{
	// TODO: Agregue aquí su código de controlador de comandos
	CString nomPBinary;

	// Definició nom fitxer .BIN
	// Entorn VGI: Obrir diàleg d'escriptura de fitxer (fitxers (*.bin)
	CFileDialog openVert(FALSE, NULL, NULL,
		OFN_FILEMUSTEXIST | OFN_HIDEREADONLY,
		_T("BIN Files(*.bin)|*.bin|All Files (*.*)|*.*||"));;

	if (openVert.DoModal() != IDOK)
		return;                 // stay with old data file
	else nomPBinary = openVert.GetPathName();
	// Entorn VGI: Variable de tipus CString 'nomPBinary' conté el nom del fitxer seleccionat

	// Entorn VGI: Conversió de la variable CString nom a la variable char *nomfitx, 
	//	compatible amb  les funcions de càrrega de fitxers fractals
	char* nomFitxerPB = CString2Char(nomPBinary);

	// Entorn VGI: Activació del contexte OpenGL
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);

	// Entorn VGI: To retrieve the compiled Binary Program shader code and write it to a file
	GLint formats = 0;
	glGetIntegerv(GL_NUM_PROGRAM_BINARY_FORMATS, &formats);
	GLint* binaryFormats = new GLint[formats];
	glGetIntegerv(GL_PROGRAM_BINARY_FORMATS, binaryFormats);

	GLint length = 0;
	glGetProgramiv(shader_programID, GL_PROGRAM_BINARY_LENGTH, &length);

	// Retrieve the binary code
	std::vector<GLubyte> buffer(length);
	GLenum* Formats = 0;
	glGetProgramBinary(shader_programID, length, NULL, (GLenum*)Formats, buffer.data());

	// Write the binary to a binary file
	FILE* sb;
	sb = fopen(nomFitxerPB, "wb");
	fwrite(buffer.data(), length, 1, sb);
	fclose(sb);

	// MISSATGE DE FITXER BEN GRAVAT o MAL GRAVAT
		//AfxMessageBox(_T("Fitxer ben gravat"));

	// Entorn VGI: Desactivació del contexte OpenGL. Permet la coexistencia d'altres contextes de generació
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);
}


/* ------------------------------------------------------------------------- */
/*   RECURSOS DE BOTONS (ToolBar) DE L'APLICACIO                             */
/* ------------------------------------------------------------------------- */
// Incloure funcions de tractament de botons

// ---------------- Entorn VGI: Funcions locals a EntornVGIView.cpp

// Log2: Càlcul del log base 2 de num
int CEntornVGIView::Log2(int num)
{
	int tlog;

	if (num >= 8192) tlog = 13;
	else if (num >= 4096) tlog = 12;
	else if (num >= 2048) tlog = 11;
	else if (num >= 1024) tlog = 10;
	else if (num >= 512) tlog = 9;
	else if (num >= 256) tlog = 8;
	else if (num >= 128) tlog = 7;
	else if (num >= 64) tlog = 6;
	else if (num >= 32) tlog = 5;
	else if (num >= 16) tlog = 4;
	else if (num >= 8) tlog = 3;
	else if (num >= 4) tlog = 2;
	else if (num >= 2) tlog = 1;
	else tlog = 0;

	return tlog;
}


// CString2char: Funció de conversió de variable CString a char * per a noms de fitxers 
char* CEntornVGIView::CString2Char(CString entrada)
{
	//char * par_sortida=" ";
	// Variable de tipus CString 'entrada' conté un string tipus CString
	//-------------------------------------------------------------------------------------
	// Conversió de la variable CString entrada a la variable char *sortida, 
	//	compatible amb la funció Carregar3DS, de càrrega de fitxers 3DS
	//	char * nomfitx = (char *)(LPCTSTR)nom;

	// Conversió variable w_char --> char *
	//	char *nomf="  ";
	//	wcstombs(nomf,strFileName.GetBuffer(3),90);
	//	char *nomf = reinterpret_cast<char *> (nom.GetBuffer(3));

	size_t origsize = wcslen(entrada.GetBuffer(3)) + 1;
	size_t convertedChars = 0;

	// Use a multibyte string to append the type of string
	// to the new string before displaying the result.
	char strConcat[] = " (char *)";
	size_t strConcatsize = (strlen(strConcat) + 1) * 2;

	// Allocate two bytes in the multibyte output string for every wide
	// character in the input string (including a wide character
	// null). Because a multibyte character can be one or two bytes,
	// you should allot two bytes for each character. Having extra
	// space for the new string is not an error, but having
	// insufficient space is a potential security problem.
	const size_t newsize = origsize * 2;
	// The new string will contain a converted copy of the original
	// string plus the type of string appended to it.
	//	char *nomfitx = new char[newsize + strConcatsize];
	char* par_sortida = new char[newsize + strConcatsize];

	// Put a copy of the converted string into nstring
	wcstombs_s(&convertedChars, par_sortida, newsize, entrada.GetBuffer(3), _TRUNCATE);
	// append the type of string to the new string.
	//----------------------------------------------------------------------------------

	// Variable de tipus char *nomfitx conté el nom del fitxer seleccionat
	return par_sortida;
}


// Refl_MaterialOff: Desactivar Reflexió de Material
void CEntornVGIView::Refl_MaterialOff()
{
	sw_material_old[0] = sw_material[0];	sw_material[0] = false;
	sw_material_old[1] = sw_material[1];	sw_material[1] = false;
	sw_material_old[2] = sw_material[2];	sw_material[2] = false;
	sw_material_old[3] = sw_material[3];	sw_material[3] = false;
}

// Refl_MaterialOn: Activar Reflexió de Material
void CEntornVGIView::Refl_MaterialOn()
{
	sw_material[0] = sw_material_old[0];
	sw_material[1] = sw_material_old[1];
	sw_material[2] = sw_material_old[2];
	sw_material[3] = sw_material_old[3];
}


// -------------------- FUNCIONS CORBES B-SPLINE, BEZIER i HERMITTE

// llegir_ptsC: Llegir punts de control de corba (spline o Bezier) d'un fitxer .crv. 
//				Retorna el nombre de punts llegits en el fitxer.
//int llegir_pts(CString nomf)
int CEntornVGIView::llegir_ptsC(char* nomf)
{
	int i, j;
	FILE* fd;

	// Inicialitzar vector punts de control de la corba spline
	for (i = 0; i < MAX_PATCH_CORBA; i = i++)
	{
		PC_t[i].x = 0.0;
		PC_t[i].y = 0.0;
		PC_t[i].z = 0.0;
	}

	//	ifstream f("altinicials.dat",ios::in);
	//    f>>i; f>>j;
	if ((fd = fopen(nomf, "rt")) == NULL)
	{
		LPCWSTR texte1 = reinterpret_cast<LPCWSTR> ("ERROR:");
		LPCWSTR texte2 = reinterpret_cast<LPCWSTR> ("File .crv was not opened");
		//MessageBox(NULL, texte1, texte2, MB_OK);
		MessageBox(texte1, texte2, MB_OK);
		//AfxMessageBox("file was not opened");
		return false;
	}
	fscanf(fd, "%d \n", &i);
	if (i == 0) return false;
	else {
		for (j = 0; j < i; j = j++)
		{	//fscanf(fd, "%f", &corbaSpline[j].x);
			//fscanf(fd, "%f", &corbaSpline[j].y);
			//fscanf(fd, "%f \n", &corbaSpline[j].z);
			fscanf(fd, "%lf %lf %lf \n", &PC_t[j].x, &PC_t[j].y, &PC_t[j].z);
		}
	}
	fclose(fd);

	return i;
}


// -------------------- FUNCIONS FITXER FONTS DE LLUM (*.lght)

// llegir_FontLlum: Llegir fitxer .lght que conté paràmetres de la font de lluym i-èssima. 
//				Retorna booleà a TRUE si s'ha fet la lectura correcte, FALSE en cas contrari.
//bool llegir_FontLlum(CString nomf)
bool CEntornVGIView::llegir_FontLlum(char* nomf)
{
	int i, j;
	FILE* fd;

	//	ifstream f("altinicials.dat",ios::in);
	//    f>>i; f>>j;
	if ((fd = fopen(nomf, "rt")) == NULL)
	{
		LPCWSTR texte1 = reinterpret_cast<LPCWSTR> ("ERROR:");
		LPCWSTR texte2 = reinterpret_cast<LPCWSTR> ("File .lght was not opened");
		//MessageBox(NULL, texte1, texte2, MB_OK);
		MessageBox(texte1, texte2, MB_OK);
		//AfxMessageBox("file was not opened");
		return false;
	}
	fscanf(fd, "%i \n", &i);
	if (i < 0 || i >= NUM_MAX_LLUMS) return false;
	else
	{
		fscanf(fd, "%i \n", &j); // Lectura llum encesa
		if (j == 0) llumGL[i].encesa = false; else llumGL[i].encesa = true;
		fscanf(fd, "%lf %lf %lf %lf\n", &llumGL[i].posicio.x, &llumGL[i].posicio.y, &llumGL[i].posicio.z, &llumGL[i].posicio.w);
		fscanf(fd, "%lf %lf %lf \n", &llumGL[i].difusa.r, &llumGL[i].difusa.g, &llumGL[i].difusa.b);
		fscanf(fd, "%lf %lf %lf \n", &llumGL[i].especular.r, &llumGL[i].especular.g, &llumGL[i].especular.b);
		fscanf(fd, "%lf %lf %lf \n", &llumGL[i].atenuacio.a, &llumGL[i].atenuacio.b, &llumGL[i].atenuacio.c);
		fscanf(fd, "%i \n", &j); // Lectura booleana font de llum restringida.
		if (j == 0) llumGL[i].restringida = false; else llumGL[i].restringida = true;
		fscanf(fd, "%lf %lf %lf \n", &llumGL[i].spotdirection.x, &llumGL[i].spotdirection.y, &llumGL[i].spotdirection.z);
		fscanf(fd, "%f \n", &llumGL[i].spotcoscutoff);
		fscanf(fd, "%f \n", &llumGL[i].spotexponent);
	}
	fclose(fd);

	return true;
}

// Conversió CString --> std::string
std::string CEntornVGIView::CString2String(const CString& cString)
{
	std::string strStd;

	for (int i = 0; i < cString.GetLength(); ++i)
	{
		if (cString[i] <= 0x7f) strStd.append(1, static_cast<char>(cString[i]));
		else strStd.append(1, '?');
	}
	return strStd;
}

void CEntornVGIView::OnObjecteBillar()
{
	objecte = BILLAR;
	modeCameraBillar = false;
	ratoliInicialitzat = false;
	m_ButoEAvall = false;
	if (::GetCapture() == m_hWnd) ReleaseCapture();
	// Reiniciem la bola blanca i les 15 boles de color quan entrem al billar.
	ReiniciaBolesBillar();

	// Per fer que el tauler surti sòlid automàticament
	ilumina = SUAU;
	test_vis = false;
	oculta = true;

	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);

	netejaVAOList();

	SetColor4d(col_obj.r, col_obj.g, col_obj.b, col_obj.a);

	Set_VAOList(GLUT_CUBE, loadglutSolidCube_EBO(1.0));
	Set_VAOList(GLU_SPHERE, loadgluSphere_EBO(0.2, 30, 30));
	Set_VAOList(GLUT_CYLINDER, loadgluCylinder_EBO(1.0f, 1.0f, 1.0f, 32, 1));

	// --- CÀRREGA DE TEXTURES DE LES BOLES ---
	// Carreguem les 16 textures des de la carpeta textures/ utilitzant loadIMA_SOIL
	texturesBoles[0] = loadIMA_SOIL("textures/ball0.png"); // Bola blanca (Cue)
	texturesBoles[1] = loadIMA_SOIL("textures/ball1.png"); // Bola 1
	texturesBoles[2] = loadIMA_SOIL("textures/ball2.png"); // Bola 2
	texturesBoles[3] = loadIMA_SOIL("textures/ball3.png"); // Bola 3
	texturesBoles[4] = loadIMA_SOIL("textures/ball4.png"); // Bola 4
	texturesBoles[5] = loadIMA_SOIL("textures/ball5.png"); // Bola 5
	texturesBoles[6] = loadIMA_SOIL("textures/ball6.png"); // Bola 6
	texturesBoles[7] = loadIMA_SOIL("textures/ball7.png"); // Bola 7
	texturesBoles[8] = loadIMA_SOIL("textures/ball8.png"); // Bola 8
	texturesBoles[9] = loadIMA_SOIL("textures/ball9.png"); // Bola 9
	texturesBoles[10] = loadIMA_SOIL("textures/ball10.png"); // Bola 10
	texturesBoles[11] = loadIMA_SOIL("textures/ball11.png"); // Bola 11
	texturesBoles[12] = loadIMA_SOIL("textures/ball12.png"); // Bola 12
	texturesBoles[13] = loadIMA_SOIL("textures/ball13.png"); // Bola 13
	texturesBoles[14] = loadIMA_SOIL("textures/ball14.png"); // Bola 14
	texturesBoles[15] = loadIMA_SOIL("textures/ball15.png"); // Bola 15

	if (ObTaulaBillar == nullptr)
	{
		COBJModel* modelBlender = new COBJModel;
		char rutaTaula[] = ".\\objectes\\mesa_billar.obj";
		if (modelBlender->LoadModel(rutaTaula) == 0)
		{
			ObTaulaBillar = modelBlender;
			OutputDebugStringA("VGI: model Blender carregat correctament.\n");
		}
		else
		{
			delete modelBlender;
			OutputDebugStringA("No sha pogut carregar la taula Blender. Sutilitza la taula original.\\n");
		}
	}

	if (ObTacBillar == nullptr)
	{
		COBJModel* modelTac = new COBJModel;
		char rutaTac[] = ".\\objectes\\tac_de_billar.obj";
		if (modelTac->LoadModel(rutaTac) != 0)
		{
			delete modelTac;
			modelTac = new COBJModel;
			char rutaTacRaiz[] = ".\\tac_de_billar.obj";
			if (modelTac->LoadModel(rutaTacRaiz) != 0)
			{
				delete modelTac;
				modelTac = nullptr;
			}
		}
		ObTacBillar = modelTac;
	}

	// Skin de la bola blanca: es recupera l'ultima triada (per defecte, la normal) i se li diu al menu.
	m_skinBlanca.CarregaPreferencia();
	if (!m_skinBlanca.SeleccionaSkin(m_skinBlanca.SkinActual()))
		m_skinBlanca.SeleccionaSkin(0);
	m_menu.EstableixSkinActiva(m_skinBlanca.SkinActual());

	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);

	// Preparem el rellotge del billar
	ultimTempsBillar = GetTickCount64();
	tempsAcumulatBillar = 0.0f;
	acumuladorFisicaBillar = 0.0f;

	// Activem el temporitzador cada 16 mil·lisegons
	SetTimer(5000, 16, NULL);

	InvalidateRect(NULL, false);
}
void CEntornVGIView::OnCameraTir()
{
	passeigEscacs = false;
	m_cameraAct = CAM_TIR;
	modeCameraBillar = false;
	ratoliInicialitzat = false;
	m_ButoEAvall = false;
	InvalidateRect(NULL, false);
}

void CEntornVGIView::OnCameraSuperior()
{
	passeigEscacs = false;
	m_cameraAct = CAM_SUPERIOR;
	modeCameraBillar = false;
	ratoliInicialitzat = false;
	m_ButoEAvall = false;
	InvalidateRect(NULL, false);
}

/* ------------------------------------------------------------------------- */
/*          MENÚ I INTERFÍCIE: BASE ARNAU + CÀMERES SOFIA + 2 JUGADORS       */
/* ------------------------------------------------------------------------- */
void CEntornVGIView::PreparaMenuInicial()
{
	wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);
	if (!eixos_programID) eixos_programID = shaderEixos.loadFileShaders(".\\shaders\\eixos.VERT", ".\\shaders\\eixos.FRAG");
	if (!shader_programID)
	{
		shader_programID = shaderLighting.loadFileShaders(".\\shaders\\gouraud_shdrML.vert", ".\\shaders\\gouraud_shdrML.frag");
		shader = GOURAUD_SHADER;
	}
	if (!eixos_Id) eixos_Id = deixos();
	glUseProgram(shader_programID);
	wglMakeCurrent(m_pDC->GetSafeHdc(), NULL);
	eixos = false;
	projeccio = PERSPECT;
	mobil = true;
	zzoom = true;
	OnObjecteBillar();
	m_menu.MostraPrincipal();
	m_enMenu = true;
	m_pausa = false;
	if (!fullscreen) OnVistaFullScreen();
	SetFocus();
}

void CEntornVGIView::ComencaPartida()
{
	m_menu.ModeEscacs(modeJocActual == MODE_ESCACS);
	m_menu.ModeFutbol(modeJocActual == MODE_FUTBOL);
	if (modeJocActual == MODE_FUTBOL) {
		futbol.reinicia(); futbol.camera = 1; m_futbolFitxaSeleccionada = true;
		futbol.equipacio[0] = m_menu.EquipFutbol(1);
		futbol.equipacio[1] = m_menu.EquipFutbol(2);
	}
	m_enMenu = false;
	m_pausa = false;
	m_segonsPartida = 0.0f;
	modeCameraBillar = false;
	ReiniciaBolesBillar();
	OnCameraTir();
	ultimTempsBillar = GetTickCount64();

	SetFocus();
	InvalidateRect(NULL, false);
}

void CEntornVGIView::ContinuaPartida()
{
	ratoliInicialitzat = false;
	if (modeJocActual == MODE_FUTBOL) futbol.pausa();
	m_enMenu = false;
	m_pausa = false;
	ultimTempsBillar = GetTickCount64();
	SetFocus();
	InvalidateRect(NULL, false);
}

void CEntornVGIView::TornaAlMenu()
{
	m_carregantEspai = false; espaiClassicBloquejat = true;
	passeigEscacs = false; modeJocActual = MODE_CLASSIC; m_menu.ModeEscacs(false); m_menu.ModeFutbol(false);
	carregantTir = false;
	m_arrossegantBlanca = false;
	m_ButoEAvall = false;
	ratoliInicialitzat = false;
	if (::GetCapture() == m_hWnd) ReleaseCapture();
	modeCameraBillar = false;
	m_menu.MostraPrincipal();
	m_enMenu = true;
	m_pausa = false;
	InvalidateRect(NULL, false);
}

void CEntornVGIView::ExecutaAccioMenu(CMenuBillar::Accio accio)
{
	switch (accio)
	{
	case CMenuBillar::ACCIO_JUGAR: modeJocActual = MODE_CLASSIC; ComencaPartida(); break;
	case CMenuBillar::ACCIO_ESCACS: m_maEscacs = true; modeJocActual = MODE_ESCACS; ComencaPartida(); break;
	case CMenuBillar::ACCIO_FUTBOL: modeJocActual = MODE_FUTBOL; ComencaPartida(); break;
	case CMenuBillar::ACCIO_REINICIAR: ComencaPartida(); break;
	case CMenuBillar::ACCIO_CONTINUAR: ContinuaPartida(); break;
	case CMenuBillar::ACCIO_JUGAR_AMB_SKIN:
	case CMenuBillar::ACCIO_SELECCIONA_SKIN:
	{
		HGLRC contextAnterior = wglGetCurrentContext();
		HDC dcAnterior = wglGetCurrentDC();
		bool aplicada = false;
		if (m_pDC != NULL && m_hRC != NULL && wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC))
		{
			aplicada = m_skinBlanca.SeleccionaSkin(m_menu.SkinMostrada());
			wglMakeCurrent(dcAnterior, contextAnterior);
		}
		if (aplicada) m_skinBlanca.DesaPreferencia();
		else OutputDebugStringA("VGI: no s'ha pogut aplicar la skin seleccionada.\n");
		m_menu.EstableixSkinActiva(m_skinBlanca.SkinActual());
		if (accio == CMenuBillar::ACCIO_JUGAR_AMB_SKIN && aplicada)
		{
			modeJocActual = MODE_CLASSIC;
			ComencaPartida();
		}
		InvalidateRect(NULL, false);
		break;
	}
	case CMenuBillar::ACCIO_MODALITATS:
		TornaAlMenu(); m_menu.MostraModalitats(); SetFocus(); InvalidateRect(NULL, false);
		break;
	case CMenuBillar::ACCIO_MENU:
		TornaAlMenu(); SetFocus(); InvalidateRect(NULL, false);
		break;
	case CMenuBillar::ACCIO_FOTO_PERFIL:
	{
		CFileDialog dlg(TRUE, nullptr, nullptr,
			OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR,
			_T("Imatges (*.jpg;*.jpeg;*.png;*.bmp)|*.jpg;*.jpeg;*.png;*.bmp||"), this);
		if (dlg.DoModal() == IDOK) {
			CStringW ruta(dlg.GetPathName());
			if (!m_menu.DesaFotoPerfil(std::wstring(ruta.GetString())))
				AfxMessageBox(_T("No s'ha pogut carregar o desar la foto. Prova una altra imatge JPG, PNG o BMP."), MB_ICONWARNING);
		}
		SetFocus(); InvalidateRect(NULL, false);
		break;
	}
	case CMenuBillar::ACCIO_SORTIR:
	{
		const bool eraCompleta = fullscreen;
		if (eraCompleta) OnVistaFullScreen();
		CWnd* marc = AfxGetMainWnd();
		if (marc && marc->MessageBox(_T("Vols sortir del joc?"), _T("Billiards Arena"), MB_YESNO | MB_ICONQUESTION) == IDYES) marc->PostMessage(WM_CLOSE);
		else { if (eraCompleta) OnVistaFullScreen(); SetFocus(); }
	}
	break;
	default: break;
	}
}
