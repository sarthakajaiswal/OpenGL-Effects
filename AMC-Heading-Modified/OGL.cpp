/* 
	ToDo: rename parameters of doubleBufferFBO() 

	FLOW: 

	scene -> floating point texture1 
	
	texture1-> texture2:texture1 as it is texture3:brightcolors 
	texture3-> texture4 (blurred) 
	texture4-> texture2 + texture3 
	
	texture4 is rendered on screen 
*/ 

// Win32 headers
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

// OpenGL header files
#include <gl/glew.h> 	// this header file must be included before gl/GL.h 
#include <gl/GL.h> 

// Custom heander files
#include "OGL.h"
#include "global.hpp" 
#include "alphabets.hpp" 
#include "imgui_manager.hpp" 

#include "vmath.h" 
using namespace vmath; 

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h" 

//OpenGL libraries
#pragma comment(lib, "glew32.lib") 
#pragma comment(lib, "opengl32.lib") 

// Macros
#define WIN_WIDTH 800
#define WIN_HEIGHT 600

int winWidth, winHeight; 

// global function declarations
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

// global variable declarations
BOOL gbFullScreen = FALSE;
HWND ghwnd = NULL;
DWORD dwstyle;
WINDOWPLACEMENT wpPrev;

//OpenGL related variables
HDC ghdc = NULL; 
HGLRC ghrc = NULL; 

// variables related to File I/O
char gszLogFileName[] = "Log.txt";
FILE *gpFile = NULL;

// Active Window related variables
BOOL gbActiveWindow = FALSE;

// Exit keypress related
BOOL gbEscapeKeyIsPressed = FALSE;

// ========= SHADER RELATED VARIABLES ========== 
GLuint headingFontProgram; 
GLuint modelViewMatrixUniform_heading = 0;
GLuint projectionMatrixUniform_heading = 0;
GLuint blendStrengthUniform_heading = 0; 

GLuint lightPositionUniform_heading = 0; 
GLuint laUniform_heading = 0; 
GLuint ldUniform_heading = 0; 
GLuint lsUniform_heading = 0; 
GLuint ksUniform_heading = 0; 
GLuint materialShininessUniform_heading = 0; 
GLuint kaUniform_heading = 0; 
GLuint kdUniform_heading = 0; 

GLuint normalMapTextureSamplerUniform_heading = 0; 
GLuint colorTextureSamplerUniform_heading = 0; 
GLuint normalMapEnableUniform_heading = 0; 

GLuint fsTextureProgram = 0; 
GLuint textureUniform_fsTexture = 0; 

GLuint brightColorSeparatorProgram = 0; 
GLuint textureUniform_brightColors = 0;

GLuint guassianBlurProgram = 0; 
GLuint textureSamplerUniform_guassianBlur = 0; 
GLuint horizontalOrVerticalUniform_guassianBlur = 0; 

GLuint blendTextureProgram = 0; 
GLuint texture1Uniform_blendProgram = 0; 
GLuint texture2Uniform_blendProgram = 0; 
GLuint exposureUniform_blendProgram = 0; 

// ========= MATRICES ============== 
mat4 perspectiveProjectionMatrix; 
mat4 perspectiveProjectionMatrix_fbo; 
mat4 viewMatrix; 

// ========= GEOMETRIES/OBJECTS ================ 
GLuint vao_quad = 0; 
GLuint vbo_quad = 0; 

GLuint vao_alphabet = 0; 
GLuint vbo_alphabet = 0; 

// ======= FBO RELATED ========== 
GLuint fbo_scene; 
GLuint rbo_scene; 
GLuint texture_scene; 

GLuint fbo_brightColors; 
GLuint rbo_brightColors; 
GLuint texture_brightColors; 

GLuint fbos_guassianBlur[2]; 
GLuint textures_guassianBlur[2]; 

// ======= TEXTURES ========== 
GLuint texture_marbleColor = 0; 
GLuint texture_marbleNormalMap = 0; 

// ========== Controls & IMGUI Related ========= 
GLfloat cameraPosX = 0.0f; 
GLfloat cameraPosY = 0.0f; 
GLfloat cameraPosZ = 5.0f; 
GLfloat cameraCenterX = 0.0f; 
GLfloat cameraCenterY = 0.0f; 
GLfloat cameraCenterZ = 0.0f; 
GLfloat cameraRotateAngle = 0.0f; 
GLfloat cameraRadius = 10.0f; 

int blurIterations = 10; 
float blendStrength = 1.0; // for blending red color on marble cracks 

// lighting related variable 
GLfloat lightAmbient[] = {0.1f, 0.1f, 0.1f, 1.0}; 
GLfloat lightDiffuse[] = {2.0f, 0.0f, 0.0f, 1.0f}; // white  
GLfloat lightSpecular[] = {2.0f, 0.0f, 0.0f, 1.0f};
GLfloat lightPosition[] = {100.0f, 100.0f, 100.0f, 1.0f}; 

GLfloat materialAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f}; 
GLfloat materialDiffuse[] = {1.0f, 2.0f, 0.0f, 1.0f}; 
GLfloat materialSpecular[] = {0.7f, 0.7f, 0.7f, 1.0f}; 
GLfloat materialShininess = 128.0f; 

// feature toggle 
bool bNormalMapping = false; 

// Entry-point function
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevinstance, LPSTR lpszCmdLine, int iCmdShow)
{
	// Function declarations
	int initialize(void);
	void resize(int, int);

	void display(void);
	void update(void);
	void uninitialize(void);

	// variable declarations
	WNDCLASSEX wndclass;
	HWND hwnd;
	MSG msg;
	TCHAR szAppName[] = TEXT("RTR6");
	BOOL bDone = FALSE;

	// code
	// Create Log file
	gpFile = fopen(gszLogFileName, "w");
	if (gpFile == NULL)
	{
		MessageBox(NULL, TEXT("Log file creation FAILED!!!"), TEXT("File I/O error"), MB_OK);
		exit(0);
	}
	else
	{
		fprintf(gpFile, "Programme Started Successfully!\n");
	}

	wndclass.cbSize = sizeof(WNDCLASSEX);
	wndclass.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC; 
	wndclass.cbClsExtra = 0;
	wndclass.cbWndExtra = 0;
	wndclass.lpfnWndProc = WndProc;
	wndclass.hInstance = hInstance;
	wndclass.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
	wndclass.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(MYICON));
	wndclass.hCursor = LoadCursor(NULL, IDC_ARROW);
	wndclass.lpszClassName = szAppName;
	wndclass.lpszMenuName = NULL;
	wndclass.hIconSm = LoadIcon(hInstance, MAKEINTRESOURCE(MYICON));

	RegisterClassEx(&wndclass);

	hwnd = CreateWindowEx(WS_EX_APPWINDOW,
					szAppName,
					TEXT("Sarthak Ayodhyaprasad Jaiswal"),
					WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_CLIPSIBLINGS | WS_VISIBLE,
					GetSystemMetrics(SM_CXSCREEN)/2 - WIN_WIDTH/2,  // X co-ordintate of window
					GetSystemMetrics(SM_CYSCREEN)/2 - WIN_HEIGHT/2, // Y co-ordintate of window
					WIN_WIDTH,	 // Width of window
					WIN_HEIGHT,	 // Height of window
					NULL,
					NULL,
					hInstance,
					NULL
				);

	ghwnd = hwnd;

	// show window
	ShowWindow(hwnd, iCmdShow);

	// Paint background of window
	UpdateWindow(hwnd);

	// Initialize
	int result = initialize();
	if (result != 0)
	{
		fprintf(gpFile, "Initialize() FAILED! \n");
		DestroyWindow(hwnd);
		hwnd = NULL;
	}
	else
	{
		fprintf(gpFile, "Initialize() Completed Successfully.\n");
	}

	// Set this window as Foreground & Active window
	SetForegroundWindow(hwnd);
	SetFocus(hwnd);

	// Game Loop
	while (bDone == FALSE)
	{
		if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) 
		{
			if (msg.message == WM_QUIT)
			{
				bDone = TRUE;
			}
			else
			{
				TranslateMessage(&msg);
				DispatchMessage(&msg);
			}
		}
		else
		{
			if (gbActiveWindow == TRUE)
			{
				if (gbEscapeKeyIsPressed == TRUE)
				{
					bDone = TRUE;
				}

				// render
				display();

				// update
				update();
			}
		}
	}

	// Uninitialize
	uninitialize();

	return ((int)msg.wParam);
}

// Callback function
LRESULT CALLBACK WndProc(HWND hwnd, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
	// function declaration 
	void toggleFullScreen(void);
	void resize(int, int); 
	void uninitialize(void); 

	// code
	if (ImGuiManager::IsEnabled() && ImGui_ImplWin32_WndProcHandler(hwnd, iMsg, wParam, lParam))
		return true;

	switch (iMsg)
	{

	case WM_CREATE:
		ZeroMemory((void *)&wpPrev, sizeof(WINDOWPLACEMENT)); 
		wpPrev.length = sizeof(WINDOWPLACEMENT);			  

		break;

	case WM_SETFOCUS:
		gbActiveWindow = TRUE;
		break;

	case WM_KILLFOCUS:
		gbActiveWindow = FALSE;
		break;

	case WM_ERASEBKGND:	
		return(0);
	
	case WM_SIZE:
		resize(LOWORD(lParam), HIWORD(lParam));
		break;

	case WM_KEYDOWN:
		switch (wParam)
		{
		case VK_ESCAPE: 
			gbEscapeKeyIsPressed = TRUE;
			break;

		default:
			break;
		}
		break;

	case WM_CHAR:
		switch (wParam)
		{
		case 'F':
		case 'f':
			if (gbFullScreen == FALSE)
			{
				toggleFullScreen();
				gbFullScreen = TRUE;
			}
			else
			{
				toggleFullScreen();
				gbFullScreen = FALSE;
			}

			break;

		default:
			break;
		}
		break;

	case WM_CLOSE:
		uninitialize();
		break;

	case WM_DESTROY:
		PostQuitMessage(0);
		break;

	default:
		break;
	}
	return (DefWindowProc(hwnd, iMsg, wParam, lParam));
}

void toggleFullScreen(void)
{
	// variable declarations
	MONITORINFO mi;

	// code
	if (gbFullScreen == FALSE)
	{
		dwstyle = GetWindowLong(ghwnd, GWL_STYLE);
		if (dwstyle & WS_OVERLAPPEDWINDOW)
		{
			ZeroMemory((void *)&mi, sizeof(MONITORINFO));
			mi.cbSize = sizeof(MONITORINFO);

			if (GetWindowPlacement(ghwnd, &wpPrev) && GetMonitorInfo(MonitorFromWindow(ghwnd, MONITORINFOF_PRIMARY), &mi))
			{
				SetWindowLong(ghwnd, GWL_STYLE, dwstyle & ~WS_OVERLAPPEDWINDOW); // '~' removes or negates value
				SetWindowPos(ghwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOZORDER | SWP_FRAMECHANGED);
			}
		}

		// ShowCursor(FALSE); // Optional step : If upon Full Screen, should the cursor be displayed
	}
	else
	{
		SetWindowPlacement(ghwnd, &wpPrev);
		SetWindowLong(ghwnd, GWL_STYLE, dwstyle | WS_OVERLAPPED); // '|' adds style , '~' removes style
		SetWindowPos(ghwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOOWNERZORDER | SWP_NOZORDER | SWP_FRAMECHANGED);
		
		ShowCursor(TRUE);
	}
}

int initialize(void)
{
	// function declarations 
	void resize(int, int);
	void resize_fbo(int width, int height); 
	void printGLInfo(void); 
	void uninitialize(void);

	GLuint loadTexture(const char* pathToImage, BOOL bFlipImage); 

	BOOL initializeFloatingPointFBO(GLuint textureWidth, GLuint textureHeight, GLuint* pfbo, GLuint* prbo, GLuint* tex); 
	BOOL initializeBufferWithNoDepthFBO(GLuint textureWidth, GLuint textureHeight, GLuint* fbo, GLuint* texture); 
	void initHeadingFontProgram(void); 
	void initBrightColorSeparatorProgram(void); 
	void initializeFullScreenTextureProgram(void); 
	void initTextureBlendProgram(void); 
	void initGuassianBlurProgram(void); 
	void initQuad(void); 

	// variable declarations
	PIXELFORMATDESCRIPTOR pfd;
	int iPixelFormatIndex = 0;
	GLenum glewResult; 

	// code
	// Pixel Format Descriptor initialisation
	ZeroMemory((void *)&pfd, sizeof(PIXELFORMATDESCRIPTOR));
	pfd.nSize = sizeof(PIXELFORMATDESCRIPTOR);
	pfd.nVersion = 1; // FFP in Windows, expects this to be 1 by default
	pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
	pfd.iPixelType = PFD_TYPE_RGBA;
	pfd.cColorBits = 32;
	pfd.cRedBits = 8;
	pfd.cGreenBits = 8;
	pfd.cBlueBits = 8;
	pfd.cAlphaBits = 8;
	pfd.cDepthBits = 32; 
	
	// getdc
	ghdc = GetDC(ghwnd);
	if (ghdc == NULL)
	{
		fprintf(gpFile, "GetDC() function FAILED! \n");
		return(-1);
	}

	// Get matching Pixel Format Index using hdc & pfd
	iPixelFormatIndex = ChoosePixelFormat(ghdc, &pfd);
	if (iPixelFormatIndex == 0)
	{
		fprintf(gpFile, "ChoosePixelFormat() FAILED! \n");
		return(-2);
	}

	// Select the Pixel Format of found index
	if (SetPixelFormat(ghdc, iPixelFormatIndex, &pfd) == FALSE)
	{
		fprintf(gpFile, "SetPixelFormat() FAILED! \n");
		return(-3);
	}

	// Create Rendering Context using hdc, pfd & iPixelFormatIndex
	ghrc = wglCreateContext(ghdc);
	if (ghrc == NULL)
	{
		fprintf(gpFile, "wglCreateContext() FAILED! \n");
		return(-4);
	}

	// Make this rendering context as current context
	if (wglMakeCurrent(ghdc, ghrc) == FALSE)
	{
		fprintf(gpFile, "wglMakeCurrent() FAILED! \n");
		return(-5);
	}

	// initialize glew 
	glewResult = glewInit(); 
	if(glewResult != GLEW_OK) 
	{
		fprintf(gpFile, "glewInit() failed\n"); 
		return (-6); 
	} 
	
	initHeadingFontProgram(); 
	initializeFullScreenTextureProgram(); 
	initBrightColorSeparatorProgram(); 
	initGuassianBlurProgram(); 
	initTextureBlendProgram(); 

	initQuad(); 

	initAlphabet_A(); 

	initializeFloatingPointFBO(
		GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), 
		&fbo_scene, &rbo_scene, &texture_scene
	); 
	initializeFloatingPointFBO(
		GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), 
		&fbo_brightColors, &rbo_brightColors, &texture_brightColors
	); 

	initializeBufferWithNoDepthFBO(
		GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), 
		&fbos_guassianBlur[0], &textures_guassianBlur[0] 
	); 
	initializeBufferWithNoDepthFBO(
		GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), 
		&fbos_guassianBlur[1], &textures_guassianBlur[1] 
	); 
	
	// depth related code 
	glClearDepth(1.0f); 
	glEnable(GL_DEPTH_TEST); 
	glDepthFunc(GL_LEQUAL); 

	texture_marbleColor = loadTexture("BlackMarble.png", FALSE); 
	texture_marbleNormalMap = loadTexture("BlackMarbleNormalMap.png", FALSE); 

	// Instruct OpenGl to choose the colour to clear the screen 
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

	// initialize ImGUI 
	if (ImGuiManager::IsEnabled() && !ImGuiManager::Initialize(ghwnd))
	{
		fprintf(gpFile, "ImGui initialization failed\n");
		return (-1);
	}

	perspectiveProjectionMatrix = mat4::identity(); 

	// Warmup resize
	resize(WIN_WIDTH, WIN_HEIGHT);
	resize_fbo(GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)); 

	return (0);
}

GLuint loadTexture(const char* pathToImage, BOOL bFlipImage) 
{
	// function prototypes 
	void uninitialize(void); 

	// variable declarations 
	GLuint texture; 
	int width, height, nrComponents; 
	unsigned char* pData = NULL; 

	// code 
	if(bFlipImage == TRUE) 
	{
		stbi_set_flip_vertically_on_load(1); 
	} 

	// get the image data 
	pData = stbi_load(pathToImage, &width, &height, &nrComponents, 0); 
	if(pData == NULL) 
	{
		fprintf(gpFile, "Texture loading failed for %s\n", pathToImage); 
		uninitialize(); 
		exit(EXIT_FAILURE); 
	}  	
	
	// generate OpenGL texture object 
	glPixelStorei(GL_UNPACK_ALIGNMENT, 4); 	
	glGenTextures(1, &texture);
	glBindTexture(GL_TEXTURE_2D, texture); 

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);  
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); 
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

	GLenum format; 
	switch(nrComponents) 
	{
		case 1: 
			format = GL_R; 
			break; 

		case 2: 
			format = GL_RG; 
			break; 

		case 3: 
			format = GL_RGB; 
			break; 

		case 4: 
			format = GL_RGBA; 
			break; 

		default: 
			format = GL_RGBA; 
			break; 
	} 

	glTexImage2D(
		GL_TEXTURE_2D, 
		0, 
		format, 
		width, 
		height, 
		0, 
		format, 
		GL_UNSIGNED_BYTE, 
		pData
	);
	glGenerateMipmap(GL_TEXTURE_2D);  

	glBindTexture(GL_TEXTURE_2D, 0); 
	stbi_image_free(pData); 
	pData = NULL; 

	fprintf(gpFile, "Texture loaded : %s\n", pathToImage); 

	stbi_set_flip_vertically_on_load(0); 

	return (texture); 
}  

BOOL initializeFloatingPointFBO(GLuint textureWidth, GLuint textureHeight, GLuint* pfbo, GLuint* prbo, GLuint* tex) 
{
	// variable declarations 
	GLint maxRenderBufferSize; 

	// code 
	// (1) Check wether textureWidth and textureHeight parameters are compatible 
	glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &maxRenderBufferSize); 
	if(maxRenderBufferSize < textureWidth || maxRenderBufferSize < textureHeight) 
	{
		fprintf(gpFile, "FBO width or height are exceeding max. render buffer size\n"); 
		return (FALSE); 
	} 

	// Create new framebuffer 
	glGenFramebuffers(1, pfbo); 

	// Bind newly created framebuffer 
	glBindFramebuffer(GL_FRAMEBUFFER, *pfbo); 

	glGenRenderbuffers(1, prbo); 
	glBindRenderbuffer(GL_RENDERBUFFER, *prbo); 

	glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, textureWidth, textureHeight); 
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, *prbo);  

	// Create an empty but full-capable and compatible texture as color buffers 
	glGenTextures(1, tex);

	glBindTexture(GL_TEXTURE_2D, *tex); 
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); 
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); 
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); 
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); 
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, textureWidth, textureHeight, 0, GL_RGBA, GL_FLOAT, NULL); 
	glGenerateMipmap(GL_TEXTURE_2D);  

	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, *tex, 0); 
	
	if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) 
	{
		fprintf(gpFile, "Two buffered floating point FBO creation incomplete\n"); 
		return (FALSE); 	
	} 
	else
	{
		fprintf(gpFile, "Two Buffered Floating point FBO created successfully\n"); 
	}
	
	glBindFramebuffer(GL_FRAMEBUFFER, 0); 
	return (TRUE); 
}  

BOOL initializeBufferWithNoDepthFBO(GLuint textureWidth, GLuint textureHeight, GLuint* fbo, GLuint* texture) 
{
	// variable declarations 
	GLint maxRenderBufferSize; 

	// code 
	// (1) Check wether textureWidth and textureHeight parameters are compatible 
	glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &maxRenderBufferSize); 
	if(maxRenderBufferSize < textureWidth || maxRenderBufferSize < textureHeight) 
	{
		fprintf(gpFile, "FBO width or height are exceeding max. render buffer size\n"); 
		return (FALSE); 
	} 

	// Create new framebuffer 
	glGenFramebuffers(1, fbo); 
	glGenTextures(1, texture);  
	
	glBindFramebuffer(GL_FRAMEBUFFER, *fbo); 
	glBindTexture(GL_TEXTURE_2D, *texture);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); 
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); 
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); 
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); 
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, textureWidth, textureHeight, 0, GL_RGBA, GL_FLOAT, NULL); 
	glGenerateMipmap(GL_TEXTURE_2D);  
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, *texture, 0); 
	
	if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) 
	{
		fprintf(gpFile, "FBO with no depth buffer creation incomplete\n"); 
		return (FALSE); 	
	} 
	else
	{
		fprintf(gpFile, "FBO with no depth buffer created successfully\n"); 
	}
	
	glBindFramebuffer(GL_FRAMEBUFFER, 0); 

	return (TRUE); 
}  

void initHeadingFontProgram(void) 
{
	// function declarations 
	void uninitialize(void); 

	// code 
	// ================= vertex shader ======================= 
	// 1) Write the shader source code 
	const GLchar* vertexShaderSourceCode = 
	"#version 460 core\n" \
	"precision lowp int;\n" \

	"in vec4 aPosition;\n" \
	"in vec3 aColor;\n" \
	"in vec2 aTexCoord;\n" \
	"in vec3 aNormal;\n" \
	"in vec3 aTangent;\n" \
	
	"out VS_OUT\n" \
	"{\n" \
	"	vec3 color;\n" \
	"	vec2 texCoord;\n" \
	"	vec3 eyeDirection;\n" \
	"	vec3 lightDirection;\n" \
	"	vec3 viewSpaceNormal;\n" \
	"} vs_out;\n" \

	"uniform mat4 uModelViewMatrix;\n" \
	"uniform mat4 uProjectionMatrix;\n" \

	"uniform vec4 uLightPosition;\n" \
	"uniform int uIsNormalMapEnabled;\n" \
	
	"void main(void)\n" \
	"{\n" \
	// calculate vertex position in view space 
	"vec4 viewSpacePosition = uModelViewMatrix * aPosition;\n" \

	"vs_out.eyeDirection = -viewSpacePosition.xyz;" \
	"vs_out.lightDirection = uLightPosition.xyz - viewSpacePosition.xyz;" \

	// if normal mapping then calculate viewDirection and lightDirection using TBN 
	"if(uIsNormalMapEnabled == 1)\n" \
	"{\n" \
		// calculate normal (N) and tanget (T) vectors in view space from incoming ovject space vectors 
		"vec3 N = normalize(mat3(uModelViewMatrix) * aNormal);\n" \
		"vec3 T = normalize(mat3(uModelViewMatrix) * aTangent);\n" \
		"vec3 B = cross(N, T);\n" \

		// light vector (L) is vector from point of intersection to the light. 
		// calulate that and multiply it by TBN Matrix 
		"vec3 L = vs_out.lightDirection;\n" \
		"vs_out.lightDirection = normalize(vec3(dot(L, T), dot(L, B), dot(L, N)));\n" \

		// the view vector is vector from point of intersection to viewer, which is in view space is simply 
		// the negative of the position 
		// calculate that and multiply by TBN matrix 
		"vec3 V = vs_out.eyeDirection;\n" \
		"vs_out.eyeDirection = normalize(vec3(dot(V, T), dot(V, B), dot(V, N)));\n" \
	"}\n" \

	// calculate normal in view space 
	"vs_out.viewSpaceNormal = mat3(uModelViewMatrix) * aNormal;" \

	"vs_out.texCoord = aTexCoord;\n" \
	"vs_out.color = aColor;\n" \

	// calculate clip-space position of each vertex
	"gl_Position = uProjectionMatrix * viewSpacePosition;" \
	"}"; 

	GLuint vertexShaderObject = glCreateShader(GL_VERTEX_SHADER); 
	glShaderSource(vertexShaderObject, 1, (const GLchar**)&vertexShaderSourceCode, NULL); 
	glCompileShader(vertexShaderObject); 

	GLint status = 0; 
	GLint infoLogLength = 0; 
	GLchar* szInfoLog = NULL; 
	glGetShaderiv(vertexShaderObject, GL_COMPILE_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetShaderiv(vertexShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetShaderInfoLog(vertexShaderObject, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "vertex shader compilation log = %s\n", szInfoLog);  
			
				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 
	
	// ======================= FRAGMENT SHADER =========================== 
	const char* fragmentShaderSourceCode = 
	"#version 460 core\n" \
	"precision lowp int;\n" \
	
	"in VS_OUT\n" \
	"{\n" \
	"	vec3 color;\n" \
	"	vec2 texCoord;\n" \
	"	vec3 eyeDirection;\n" \
	"	vec3 lightDirection;\n" \
	"	vec3 viewSpaceNormal;\n" \
	"} fs_in;\n" \

	"uniform vec4 uLightPosition;" \
	"uniform vec3 uLightAmbient;" \
	"uniform vec3 uLightDiffuse;" \
	"uniform vec3 uLightSpecular;" \
	"uniform float uMaterialShininess;" \

	"uniform vec3 uMaterialAmbient;" \
	"uniform vec3 uMaterialDiffuse;" \
	"uniform vec3 uMaterialSpecular;" \

	// normal mapping related 
	"uniform sampler2D uNormalMapSampler;\n" \
	"uniform sampler2D uColorTextureSampler;\n" \
	"uniform int uIsNormalMapEnabled;\n" \

	"uniform float uBlendStrength;\n" \

	"out vec4 FragColor;\n" \

	"void main(void)" \
	"{" \
	// normalize incoming L, V vectors
	"vec3 normalizedEyeDirection = normalize(fs_in.eyeDirection);" \
	"vec3 normalizedLightDirection = normalize(fs_in.lightDirection);" \

	// if normal mapping enabled calculate normal using bump map else use normal passed as attribute 
	"vec3 normal;\n" \
	"if(uIsNormalMapEnabled == 1)\n" \
	"	normal = normalize(texture(uNormalMapSampler, fs_in.texCoord).rgb * 2.0 - vec3(1.0));\n" \
	"else\n" \
	"	normal = fs_in.viewSpaceNormal;\n" \

	// calulate R (for specular) 
	"vec3 reflectionVector = reflect(-normalizedLightDirection, normal);" \

	// calculate the diffuse and specular contributions for each FRAGMENT 
	"vec3 texture_color = texture(uColorTextureSampler, fs_in.texCoord).rgb;" \

	"vec3 ambient = texture_color * uLightAmbient * uMaterialAmbient;" \
	"vec3 diffuse = max(dot(normal, normalizedLightDirection), 0.0) * texture_color;" \
	"vec3 specular_albedo = uLightSpecular * uMaterialSpecular;" \
	"vec3 specular = pow(max(dot(reflectionVector, normalizedEyeDirection), 0.0), uMaterialShininess) * specular_albedo;" \

	"vec3 color = ambient + diffuse + specular;\n" \

	// use blending to add sparkle like highlight 
	"	float yellowMask = min(color.r, color.g) - color.b;\n" \
	"	yellowMask = clamp(yellowMask*5.0, 0.0, 1.0);\n" \
	"	vec3 blendedColor = mix(color.rgb, fs_in.color, yellowMask*uBlendStrength);\n" \

	"FragColor = vec4(blendedColor, 1.0f);" \
	"}"; 

	GLuint fragmentShaderObject = glCreateShader(GL_FRAGMENT_SHADER); 

	glShaderSource(fragmentShaderObject, 1, (const GLchar**)&fragmentShaderSourceCode, NULL); 
	glCompileShader(fragmentShaderObject); 

	status = 0; 
	infoLogLength = 0; 
	szInfoLog = NULL; 

	glGetShaderiv(fragmentShaderObject, GL_COMPILE_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetShaderiv(fragmentShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetShaderInfoLog(fragmentShaderObject, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "Fragment shader compilation log = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	}

	// ================================= create, attach, link shader program object =========================== 
	// 1) Create shader program object 
	headingFontProgram = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(headingFontProgram, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(headingFontProgram, AMC_ATTRIBUTE_POSITION, "aPosition"); 
	glBindAttribLocation(headingFontProgram, AMC_ATTRIBUTE_COLOR, "aColor"); 
	glBindAttribLocation(headingFontProgram, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord"); 
	glBindAttribLocation(headingFontProgram, AMC_ATTRIBUTE_NORMAL, "aNormal"); 
	glBindAttribLocation(headingFontProgram, AMC_ATTRIBUTE_TANGENT, "aTangent"); 

	glAttachShader(headingFontProgram, fragmentShaderObject); 

	// 3) tell to link shader objects to shader program objects 
	glLinkProgram(headingFontProgram); 

	// 4) check for link error log 
	status = 0; 
	infoLogLength = 0; 
	szInfoLog = 0; 
	glGetProgramiv(headingFontProgram, GL_LINK_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetProgramiv(headingFontProgram, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetProgramInfoLog(headingFontProgram, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "shader program object = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 

	// ----- SENDING DATA INTO UNIFORM ---------- 
	modelViewMatrixUniform_heading = glGetUniformLocation(headingFontProgram, "uModelViewMatrix"); 
	projectionMatrixUniform_heading = glGetUniformLocation(headingFontProgram, "uProjectionMatrix"); 
	lightPositionUniform_heading = glGetUniformLocation(headingFontProgram, "uLightPosition"); 
	laUniform_heading = glGetUniformLocation(headingFontProgram, "uLightAmbient"); 
	ldUniform_heading = glGetUniformLocation(headingFontProgram, "uLightDiffuse"); 
	lsUniform_heading = glGetUniformLocation(headingFontProgram, "uLightSpecular"); 
	materialShininessUniform_heading = glGetUniformLocation(headingFontProgram, "uMaterialShininess"); 
	kaUniform_heading = glGetUniformLocation(headingFontProgram, "uMaterialAmbient"); 
	kdUniform_heading = glGetUniformLocation(headingFontProgram, "uMaterialDiffuse"); 
	ksUniform_heading = glGetUniformLocation(headingFontProgram, "uMaterialSpecular"); 

	// normal mapping
	normalMapTextureSamplerUniform_heading = glGetUniformLocation(headingFontProgram, "uNormalMapSampler"); 
	colorTextureSamplerUniform_heading = glGetUniformLocation(headingFontProgram, "uColorTextureSampler"); 
	normalMapEnableUniform_heading = glGetUniformLocation(headingFontProgram, "uIsNormalMapEnabled"); 
	
	blendStrengthUniform_heading = glGetUniformLocation(headingFontProgram, "uBlendStrength"); 
} 

void initBrightColorSeparatorProgram(void) 
{
	// function declarations 
	void uninitialize(void); 

	// code 
	// ================= vertex shader ======================= 
	// 1) Write the shader source code 
	const GLchar* vertexShaderSourceCode = 
	"#version 460 core\n" \

	"in vec4 aPosition;\n" \
	"in vec2 aTexCoord;\n" \
	
	"out vec2 out_texCoord;\n" \
	"out vec3 out_color;\n" \
	
	"void main(void) \n" \
	"{\n" \
	"gl_Position = aPosition;\n" \
	"out_texCoord = aTexCoord;\n" \
	"}\n"; 

	GLuint vertexShaderObject = glCreateShader(GL_VERTEX_SHADER); 
	glShaderSource(vertexShaderObject, 1, (const GLchar**)&vertexShaderSourceCode, NULL); 
	glCompileShader(vertexShaderObject); 

	GLint status = 0; 
	GLint infoLogLength = 0; 
	GLchar* szInfoLog = NULL; 
	glGetShaderiv(vertexShaderObject, GL_COMPILE_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetShaderiv(vertexShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetShaderInfoLog(vertexShaderObject, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "vertex shader compilation log = %s\n", szInfoLog);  
			
				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 
	
	// ======================= FRAGMENT SHADER =========================== 
	const char* fragmentShaderSourceCode = 
	"#version 460 core\n" \

	"in vec2 out_texCoord;\n" \
	
	"uniform sampler2D uTexture;\n" \
	"out vec4 FragColor;\n" \

	"void main(void)\n" \
	"{\n" \
	"	vec4 textureColor = texture(uTexture, out_texCoord);\n" \

	"	float brightness = dot(textureColor.rgb, vec3(0.2126, 0.7152, 0.122));\n" \
	"	if(brightness > 1.0)\n" \
	"		FragColor = textureColor;\n" \
	"	else\n" \
	"		FragColor = vec4(0.0, 0.0, 0.0, 1.0);\n" \
	"}\n"; 

	GLuint fragmentShaderObject = glCreateShader(GL_FRAGMENT_SHADER); 

	glShaderSource(fragmentShaderObject, 1, (const GLchar**)&fragmentShaderSourceCode, NULL); 
	glCompileShader(fragmentShaderObject); 

	status = 0; 
	infoLogLength = 0; 
	szInfoLog = NULL; 

	glGetShaderiv(fragmentShaderObject, GL_COMPILE_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetShaderiv(fragmentShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetShaderInfoLog(fragmentShaderObject, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "Fragment shader compilation log = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	}

	// ================================= create, attach, link shader program object =========================== 
	// 1) Create shader program object 
	brightColorSeparatorProgram = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(brightColorSeparatorProgram, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(brightColorSeparatorProgram, AMC_ATTRIBUTE_POSITION, "aPosition"); 
	glBindAttribLocation(brightColorSeparatorProgram, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord"); 

	glAttachShader(brightColorSeparatorProgram, fragmentShaderObject); 

	// 3) tell to link shader objects to shader program objects 
	glLinkProgram(brightColorSeparatorProgram); 

	// 4) check for link error log 
	status = 0; 
	infoLogLength = 0; 
	szInfoLog = 0; 
	glGetProgramiv(brightColorSeparatorProgram, GL_LINK_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetProgramiv(brightColorSeparatorProgram, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetProgramInfoLog(brightColorSeparatorProgram, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "shader program object = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 

	// ----- SENDING DATA INTO UNIFORM ---------- 
	textureUniform_brightColors = glGetUniformLocation(brightColorSeparatorProgram, "uTexture"); 
} 

void initGuassianBlurProgram(void) 
{
	// function declarations 
	void uninitialize(void); 

	// code 
	// ================= vertex shader ======================= 
	// 1) Write the shader source code 
	const GLchar* vertexShaderSourceCode = 
	"#version 460 core\n" \

	"in vec4 aPosition;\n" \
	"in vec2 aTexCoord;\n" \

	"out vec2 out_texCoord;\n" \
	
	"void main(void) \n" \
	"{\n" \
	"	gl_Position = aPosition;\n" \
	"	out_texCoord = aTexCoord;\n" \
	"}\n"; 

	GLuint vertexShaderObject = glCreateShader(GL_VERTEX_SHADER); 
	glShaderSource(vertexShaderObject, 1, (const GLchar**)&vertexShaderSourceCode, NULL); 
	glCompileShader(vertexShaderObject); 

	GLint status = 0; 
	GLint infoLogLength = 0; 
	GLchar* szInfoLog = NULL; 
	glGetShaderiv(vertexShaderObject, GL_COMPILE_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetShaderiv(vertexShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetShaderInfoLog(vertexShaderObject, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "vertex shader compilation log = %s\n", szInfoLog);  
			
				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 
	
	// ======================= FRAGMENT SHADER =========================== 
	const char* fragmentShaderSourceCode = 
	"#version 460 core\n" \

	"in vec2 out_texCoord;\n" \

	"uniform sampler2D uTextureSampler;\n" \
	"uniform int uHorizontalOrVertical;\n" \

	"uniform float weight[5] = float[] (0.227027, 0.1945946, 0.1216216, 0.054054, 0.016216);\n" \

	"out vec4 FragColor;\n" \

	"void main(void)\n" \
	"{\n" \
	"	vec2 tex_offset = 1.0 / textureSize(uTextureSampler, 0);\n" \
	"	vec3 result = texture(uTextureSampler, out_texCoord).rgb * weight[0];\n" \

	"	if(uHorizontalOrVertical == 0)\n" \
	"	{\n" \
	"		for(int i = 1; i < 5; ++i)\n" \
	"		{\n" \
	"			result += texture(uTextureSampler, out_texCoord + vec2(tex_offset.x*i, 0.0)).rgb * weight[i];\n" \
	"			result += texture(uTextureSampler, out_texCoord - vec2(tex_offset.x*i, 0.0)).rgb * weight[i];\n" \
	"		}\n" \
	"	}\n" \
	"	else\n" \
	"	{\n" \
	"		for(int i = 1; i < 5; ++i)\n" \
	"		{\n" \
	"			result += texture(uTextureSampler, out_texCoord + vec2(0.0, tex_offset.y*i)).rgb * weight[i];\n" \
	"			result += texture(uTextureSampler, out_texCoord - vec2(0.0, tex_offset.y*i)).rgb * weight[i];\n" \
	"		}\n" \
	"	}\n" \

	"	FragColor = vec4(result, 1.0);\n" \
	"}\n"; 

	GLuint fragmentShaderObject = glCreateShader(GL_FRAGMENT_SHADER); 

	glShaderSource(fragmentShaderObject, 1, (const GLchar**)&fragmentShaderSourceCode, NULL); 
	glCompileShader(fragmentShaderObject); 

	status = 0; 
	infoLogLength = 0; 
	szInfoLog = NULL; 

	glGetShaderiv(fragmentShaderObject, GL_COMPILE_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetShaderiv(fragmentShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetShaderInfoLog(fragmentShaderObject, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "Fragment shader compilation log = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	}

	// ================================= create, attach, link shader program object =========================== 
	// 1) Create shader program object 
	guassianBlurProgram = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(guassianBlurProgram, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(guassianBlurProgram, AMC_ATTRIBUTE_POSITION, "aPosition"); // address fixation 
	glBindAttribLocation(guassianBlurProgram, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord");

	glAttachShader(guassianBlurProgram, fragmentShaderObject); 

	// 3) tell to link shader objects to shader program objects 
	glLinkProgram(guassianBlurProgram); 

	// 4) check for link error log 
	status = 0; 
	infoLogLength = 0; 
	szInfoLog = 0; 
	glGetProgramiv(guassianBlurProgram, GL_LINK_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetProgramiv(guassianBlurProgram, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetProgramInfoLog(guassianBlurProgram, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "shader program object = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 

	// ----- SENDING DATA INTO UNIFORM ---------- 
	textureSamplerUniform_guassianBlur = glGetUniformLocation(guassianBlurProgram, "uTextureSampler"); 
	horizontalOrVerticalUniform_guassianBlur = glGetUniformLocation(guassianBlurProgram, "uHorizontalOrVertical"); 
} 

void initTextureBlendProgram(void) 
{
	// function declarations 
	void uninitialize(void); 

	// code 
	// ================= vertex shader ======================= 
	// 1) Write the shader source code 
	const GLchar* vertexShaderSourceCode = 
	"#version 460 core\n" \

	"in vec4 aPosition;\n" \
	"in vec2 aTexCoord;\n" \

	"out vec2 out_texCoord;\n" \
	
	"void main(void) \n" \
	"{\n" \
	"	gl_Position = aPosition;\n" \
	"	out_texCoord = aTexCoord;\n" \
	"}\n"; 

	GLuint vertexShaderObject = glCreateShader(GL_VERTEX_SHADER); 
	glShaderSource(vertexShaderObject, 1, (const GLchar**)&vertexShaderSourceCode, NULL); 
	glCompileShader(vertexShaderObject); 

	GLint status = 0; 
	GLint infoLogLength = 0; 
	GLchar* szInfoLog = NULL; 
	glGetShaderiv(vertexShaderObject, GL_COMPILE_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetShaderiv(vertexShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetShaderInfoLog(vertexShaderObject, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "vertex shader compilation log = %s\n", szInfoLog);  
			
				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 
	
	// ======================= FRAGMENT SHADER =========================== 
	const char* fragmentShaderSourceCode = 
	"#version 460 core\n" \

	"in vec2 out_texCoord;\n" \

	"uniform sampler2D uTexture1;\n" \
	"uniform sampler2D uTexture2;\n" \
	"uniform float uExposure;\n" \

	"out vec4 FragColor;\n" \

	"void main(void)\n" \
	"{\n" \
	"	const float gamma = 2.2;\n" \
	
	"	vec3 tex1Color = texture(uTexture1, out_texCoord).rgb;\n" \
	"	vec3 tex2Color = texture(uTexture2, out_texCoord).rgb;\n" \

	// additive blending 
	"	vec3 result = tex1Color + tex2Color;\n" \

	// // tone mapping 
	// "	vec3 result = vec3(1.0) - exp(-tex2Color * uExposure);\n" \
	// // gamma correction 
	// "	result = pow(result, vec3(1.0/gamma));\n" \

	"	FragColor = vec4(result, 1.0);\n" \
	"}\n"; 

	GLuint fragmentShaderObject = glCreateShader(GL_FRAGMENT_SHADER); 

	glShaderSource(fragmentShaderObject, 1, (const GLchar**)&fragmentShaderSourceCode, NULL); 
	glCompileShader(fragmentShaderObject); 

	status = 0; 
	infoLogLength = 0; 
	szInfoLog = NULL; 

	glGetShaderiv(fragmentShaderObject, GL_COMPILE_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetShaderiv(fragmentShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetShaderInfoLog(fragmentShaderObject, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "Fragment shader compilation log = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	}

	// ================================= create, attach, link shader program object =========================== 
	// 1) Create shader program object 
	blendTextureProgram = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(blendTextureProgram, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(blendTextureProgram, AMC_ATTRIBUTE_POSITION, "aPosition"); // address fixation 
	glBindAttribLocation(blendTextureProgram, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord");

	glAttachShader(blendTextureProgram, fragmentShaderObject); 

	// 3) tell to link shader objects to shader program objects 
	glLinkProgram(blendTextureProgram); 

	// 4) check for link error log 
	status = 0; 
	infoLogLength = 0; 
	szInfoLog = 0; 
	glGetProgramiv(blendTextureProgram, GL_LINK_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetProgramiv(blendTextureProgram, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetProgramInfoLog(blendTextureProgram, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "shader program object = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 

	// ----- SENDING DATA INTO UNIFORM ---------- 
	texture1Uniform_blendProgram = glGetUniformLocation(blendTextureProgram, "uTexture1"); 
	texture2Uniform_blendProgram = glGetUniformLocation(blendTextureProgram, "uTexture2"); 
} 

void initializeFullScreenTextureProgram(void) 
{
	// function declarations 
	void uninitialize(void); 

	// ================= vertex shader ======================= 
	// 1) Write the shader source code 
	const GLchar* vertexShaderSourceCode = 
	"#version 460 core\n" \
	"in vec4 aPosition;\n" \
	"in vec2 aTexCoord;\n" \
	"out vec2 out_texCoord;\n" \
	"void main(void) \n" \
	"{\n" \
	"out_texCoord = aTexCoord;\n" \
	"gl_Position = aPosition;\n" \
	"}\n"; 

	GLuint vertexShaderObject = glCreateShader(GL_VERTEX_SHADER); 
	glShaderSource(vertexShaderObject, 1, (const GLchar**)&vertexShaderSourceCode, NULL); 
	glCompileShader(vertexShaderObject); 

	GLint status = 0; 
	GLint infoLogLength = 0; 
	GLchar* szInfoLog = NULL; 
	glGetShaderiv(vertexShaderObject, GL_COMPILE_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetShaderiv(vertexShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetShaderInfoLog(vertexShaderObject, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "vertex shader compilation log = %s\n", szInfoLog);  
			
				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 
	
	// ======================= FRAGMENT SHADER =========================== 
	const char* fragmentShaderSourceCode = 
	"#version 460 core\n" \
	"out vec4 FragColor;"
	"in vec2 out_texCoord;\n" \
	"uniform sampler2D uTexture;\n" \
	"void main(void)\n" \
	"{\n" \
	"FragColor = texture(uTexture, out_texCoord);\n" \
	"}\n"; 

	GLuint fragmentShaderObject = glCreateShader(GL_FRAGMENT_SHADER); 

	glShaderSource(fragmentShaderObject, 1, (const GLchar**)&fragmentShaderSourceCode, NULL); 
	glCompileShader(fragmentShaderObject); 

	status = 0; 
	infoLogLength = 0; 
	szInfoLog = NULL; 

	glGetShaderiv(fragmentShaderObject, GL_COMPILE_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetShaderiv(fragmentShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetShaderInfoLog(fragmentShaderObject, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "Fragment shader compilation log = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	}

	// ================================= create, attach, link shader program object =========================== 
	// 1) Create shader program object 
	fsTextureProgram = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(fsTextureProgram, vertexShaderObject);  
	glBindAttribLocation(fsTextureProgram, AMC_ATTRIBUTE_POSITION, "aPosition"); 
	glBindAttribLocation(fsTextureProgram, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord"); 
	glAttachShader(fsTextureProgram, fragmentShaderObject); 

	// 3) tell to link shader objects to shader program objects 
	glLinkProgram(fsTextureProgram); 

	// 4) check for link error log 
	status = 0; 
	infoLogLength = 0; 
	szInfoLog = 0; 
	glGetProgramiv(fsTextureProgram, GL_LINK_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetProgramiv(fsTextureProgram, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetProgramInfoLog(fsTextureProgram, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "shader program object = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 

	// ----- SENDING DATA INTO UNIFORM ---------- 
	textureUniform_fsTexture = glGetUniformLocation(fsTextureProgram, "uTexture"); 
} 

void initQuad(void) 
{
	const GLfloat quad_PCNT[] =
	{						 
		// position				// color			 // normals				// texcoords
		1.0f,  1.0f, 0.0f,		0.0f, 1.0f, 0.0f,	 0.0f,  1.0f,  0.0f,	1.0f, 1.0f,
		-1.0f,  1.0f, 0.0f,		0.0f, 1.0f, 0.0f,	 0.0f,  1.0f,  0.0f,	0.0f, 1.0f,
		-1.0f,  -1.0f,  0.0f,	0.0f, 1.0f, 0.0f,	 0.0f,  1.0f,  0.0f,	0.0f, 0.0f,
		1.0f,  -1.0f,  0.0f,	0.0f, 1.0f, 0.0f,	 0.0f,  1.0f,  0.0f,	1.0f, 0.0f,
	};

	// quad 
	glGenVertexArrays(1, &vao_quad); // vao-vertex array object 
	glBindVertexArray(vao_quad); 
	
	// create a common vbo for p, c, n, t 
	glGenBuffers(1, &vbo_quad); 
	glBindBuffer(GL_ARRAY_BUFFER, vbo_quad); 
	glBufferData(GL_ARRAY_BUFFER, sizeof(quad_PCNT), quad_PCNT, GL_STATIC_DRAW); 

	// for position 
	glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 11*sizeof(float), (void*)(0 * sizeof(float))); 
	glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION); 
	
	// for color 
	glVertexAttribPointer(AMC_ATTRIBUTE_COLOR, 3, GL_FLOAT, GL_FALSE, 11*sizeof(float), (void*)(3 * sizeof(float))); 
	glEnableVertexAttribArray(AMC_ATTRIBUTE_COLOR); 

	// for normals 
	glVertexAttribPointer(AMC_ATTRIBUTE_NORMAL, 3, GL_FLOAT, GL_FALSE, 11*sizeof(float), (void*)(6 * sizeof(float))); 
	glEnableVertexAttribArray(AMC_ATTRIBUTE_NORMAL); 

	// for texCoords 
	glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GL_FLOAT, GL_FALSE, 11*sizeof(float), (void*)(9*sizeof(float))); 
	glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD); 

	glBindVertexArray(0); 
} 

void resize(int width, int height)
{
	// code
	// If height accidentally becomes 0 or less, then make it 1
	if(height <= 0)
	{
		height = 1;
	}

	winWidth = width; 
	winHeight = height; 

	// Set the View port
	glViewport(0, 0, (GLsizei)(width), (GLsizei)(height)); 

	perspectiveProjectionMatrix = vmath::perspective(
		45.0f, // fov 
		(GLfloat)width/(GLfloat)height, // aspect ratio 
		0.1f, // near 
		100.f // far  
	); 
}

void resize_fbo(int width, int height)
{
	// code
	// If height accidentally becomes 0 or less, then make it 1
	if(height <= 0)
	{
		height = 1;
	}

	// Set the View port
	glViewport(0, 0, (GLsizei)(width), (GLsizei)(height)); 

	perspectiveProjectionMatrix_fbo = vmath::perspective(
		45.0f, // fov 
		(GLfloat)width/(GLfloat)height, // aspect ratio 
		0.1f, // near 
		100.f // far  
	); 
}

void display(void)
{
	// function declarations 
	void renderTriangle(void); 
	void drawQuad(void); 

	// code
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); 

	if (ImGuiManager::IsEnabled())
	{
		// Start new ImGui frame
		ImGuiManager::NewFrame();
	}

	mat4 modelMatrix = mat4::identity(); 
	mat4 modelViewProjectionMatrix = mat4::identity(); 
	mat4 translationMatrix = mat4::identity(); 

	// PASS1 => scene to floating point FBO: fbo_scene 
	glBindFramebuffer(GL_FRAMEBUFFER, fbo_scene); 
	glClearColor(0.1, 0.1, 0.1, 1.0); 
	glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT); 
	glViewport(0, 0, winWidth, winHeight); 

	glUseProgram(headingFontProgram); 

	cameraPosX = cameraRadius * cos(cameraRotateAngle * 3.14/180.0); 
	cameraPosZ = cameraRadius * sin(cameraRotateAngle * 3.14/180.0); 
	viewMatrix = vmath::lookat(
		vec3(cameraPosX, cameraPosY, cameraPosZ), 
		vec3(cameraCenterX, cameraCenterY, cameraCenterZ), 
		vec3(0.0, 1.0, 0.0)
	);  

	mat4 modelViewMatrix = viewMatrix * modelMatrix; 
	
	glUniformMatrix4fv(modelViewMatrixUniform_heading, 1, GL_FALSE, modelViewMatrix); 
	glUniformMatrix4fv(projectionMatrixUniform_heading, 1, GL_FALSE, perspectiveProjectionMatrix);   
	glUniform1f(blendStrengthUniform_heading, blendStrength); 
	glUniform4fv(lightPositionUniform_heading, 1, lightPosition);  
	glUniform3fv(laUniform_heading, 1, lightAmbient);  
	glUniform3fv(ldUniform_heading, 1, lightDiffuse);  
	glUniform3fv(lsUniform_heading, 1, lightSpecular);  
	glUniform1f(materialShininessUniform_heading, materialShininess); 
	glUniform3fv(kaUniform_heading, 1, materialAmbient);  
	glUniform3fv(kdUniform_heading, 1, materialDiffuse);  
	glUniform3fv(ksUniform_heading, 1, materialSpecular);  

	// normal map related 
	if(bNormalMapping == true) 
	{
		glUniform1i(normalMapEnableUniform_heading, 1);  
		glActiveTexture(GL_TEXTURE0); 
		glBindTexture(GL_TEXTURE_2D, texture_marbleNormalMap); 
		glUniform1i(normalMapTextureSamplerUniform_heading, 0); 
	} 
	else
	{ 
		glUniform1i(normalMapEnableUniform_heading, 0);  
	} 
	glActiveTexture(GL_TEXTURE1); 
	glBindTexture(GL_TEXTURE_2D, texture_marbleColor); 
	glUniform1i(colorTextureSamplerUniform_heading, 1); 

	renderAlphabet_A(); 

	glUseProgram(0); 

	glBindFramebuffer(GL_FRAMEBUFFER, 0); 

	// ========= PASS 2: EXTRACTING BRIGHT COLORS FROM SCENE TEXTURE ========== 
	glBindFramebuffer(GL_FRAMEBUFFER, fbo_brightColors); 
	glClearColor(0.1, 0.0, 0.0, 1.0); 
	glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT); 
	glViewport(0, 0, winWidth, winHeight); 

	glUseProgram(brightColorSeparatorProgram); 

	glActiveTexture(GL_TEXTURE0); 
	glBindTexture(GL_TEXTURE_2D, texture_scene); 
	glUniform1i(colorTextureSamplerUniform_heading, 0); 

	drawQuad(); 

	glBindFramebuffer(GL_FRAMEBUFFER, 0); 

	// ******* TO FBO > BRIGHT COLOR TEXTURE TO GUASSIAB BLUR TEXTURE ******** 

	bool fboPingPong = false; 
	for(unsigned int i = 0; i < blurIterations; ++i) 
	{
		GLuint fboToBeBound; 
		GLuint inputTexture; 
		bool horizontalOrVertical = 0; 
		
		if(fboPingPong == false) 
		{
			fboToBeBound = fbos_guassianBlur[0]; 
			inputTexture = textures_guassianBlur[1]; 
			horizontalOrVertical = 0; 
		} 
		else 
		{
			fboToBeBound = fbos_guassianBlur[1]; 
			inputTexture = textures_guassianBlur[0]; 
			horizontalOrVertical = 1; 
		} 

		if(i==0) 
			inputTexture = texture_brightColors; 
		
		glUseProgram(guassianBlurProgram); 
		glBindFramebuffer(GL_FRAMEBUFFER, fboToBeBound); 
		glClearColor(0.1, 0.1, 0.1, 1.0); 
		glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT); 
		glViewport(0, 0, winWidth, winHeight); 

		glActiveTexture(GL_TEXTURE0); 
		glBindTexture(GL_TEXTURE_2D, inputTexture); 
		glUniform1i(textureSamplerUniform_guassianBlur, 0); 
		glUniform1i(horizontalOrVerticalUniform_guassianBlur, horizontalOrVertical); 
		drawQuad(); 
		glUseProgram(0); 

		glBindFramebuffer(GL_FRAMEBUFFER, 0); 

		fboPingPong = !fboPingPong; 
	} 

	// // ****************** TO SCREEN ******************* 
	resize(winWidth, winHeight); 
	glClearColor(0.0, 0.0, 0.0, 1.0);
	glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT); 

	glUseProgram(blendTextureProgram); 

	glActiveTexture(GL_TEXTURE0); 
	glBindTexture(GL_TEXTURE_2D, texture_scene); 
	glUniform1i(texture2Uniform_blendProgram, 0);

	glActiveTexture(GL_TEXTURE1); 
	glBindTexture(GL_TEXTURE_2D, textures_guassianBlur[0]); 
	glUniform1i(texture2Uniform_blendProgram, 1); 

	drawQuad(); 

	glBindTexture(GL_TEXTURE_2D, 0); 
	glUseProgram(0); 

	// ************** CHECK FBO TEXTURES *************** 
	// scene 
	glViewport(10, 600, 300, 180); 
	glUseProgram(fsTextureProgram);
	glActiveTexture(GL_TEXTURE0); 
	glBindTexture(GL_TEXTURE_2D, texture_scene); 
	glUniform1i(textureUniform_fsTexture, 0);  
	drawQuad(); 
	glBindTexture(GL_TEXTURE_2D, 0); 
	glUseProgram(0); 

	// bright colors  
	glViewport(10, 500, 500, 350); 
	glUseProgram(fsTextureProgram);
	glActiveTexture(GL_TEXTURE0); 
	glBindTexture(GL_TEXTURE_2D, texture_brightColors); 
	glUniform1i(textureUniform_fsTexture, 0);  
	drawQuad(); 
	glBindTexture(GL_TEXTURE_2D, 0); 
	glUseProgram(0); 

	// burr  
	glViewport(1000, 400, 480, 270);
	glUseProgram(fsTextureProgram);
	glActiveTexture(GL_TEXTURE0); 
	glBindTexture(GL_TEXTURE_2D, textures_guassianBlur[0]); 
	glUniform1i(textureUniform_fsTexture, 0);  
	drawQuad(); 
	glBindTexture(GL_TEXTURE_2D, 0); 
	glUseProgram(0); 

	// Render ImGui debug window and other UI elements
	if (ImGuiManager::IsEnabled())
	{
		ImGuiManager::RenderDebugWindow();
		ImGuiManager::Render();
	}

	// Swap the buffers
	SwapBuffers(ghdc);
}

void drawQuad(void) 
{
	glBindVertexArray(vao_quad); 
	glDrawArrays(GL_TRIANGLE_FAN, 0, 4);  
	glBindVertexArray(0); 
} 

void update(void)
{
	// code
}

void uninitialize(void)
{
	
	// function declarations
	void toggleFullScreen(void);
	void uninitializeProgram(GLuint* pShaderProgram); 

	// code
	// Cleanup ImGui
	if (ImGuiManager::IsEnabled())
	{
		ImGuiManager::Cleanup();
	}

	// If iser is exiting FullScreen, then restore screen/window
	if ( gbFullScreen == TRUE)
	{
		toggleFullScreen();
	}
	gbFullScreen = FALSE;

	uninitializeProgram(&headingFontProgram); 

	// Make hdc as current context by releasing rendering context as current context
	if (wglGetCurrentContext() == ghrc)
	{
		wglMakeCurrent(NULL, NULL);
	}

	// Delete the rendering context
	if (ghrc)
	{
		wglDeleteContext(ghrc);
		ghrc = NULL;
	}

	// Relese the DC
	if (ghdc)
	{
		ReleaseDC(ghwnd, ghdc);
		ghdc = NULL;
	}

	// Destroy window
	if (ghwnd)
	{
		DestroyWindow(ghwnd);
		ghwnd = NULL;
	}

	// close the file
	if (gpFile)
	{
		fprintf(gpFile, "Programme Terminated Successfully.");
		fclose(gpFile);
		gpFile = NULL;
	}
}

void uninitializeProgram(GLuint* pShaderProgram) 
{
	if(pShaderProgram) 
	{
		GLuint programObject = *pShaderProgram; 

		if(programObject) 
		{
			glUseProgram(programObject); 
			
			GLint numShaders; 
			glGetProgramiv(programObject, GL_ATTACHED_SHADERS, &numShaders); 
			if(numShaders > 0) 
			{
				GLuint* pShaders = (GLuint*)malloc(numShaders * sizeof(GLuint)); 
				if(pShaders != NULL) 
				{
					glGetAttachedShaders(programObject, numShaders, NULL, pShaders);
					
					for(GLint i = 0; i < numShaders; ++i) 
					{
						glDetachShader(programObject, pShaders[i]); 
						glDeleteShader(pShaders[i]); 
						pShaders[i] = 0; 
					}

					free(pShaders); 
					pShaders = 0; 
				}
			}

			glUseProgram(0); 
			glDeleteProgram(programObject);   
		}

		*pShaderProgram = 0; 
	} 
} 

