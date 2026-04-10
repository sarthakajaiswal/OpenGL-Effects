// Win32 headers
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

// imgui 
#include "ImGui/imgui.h" 
#include "ImGui/imgui_impl_win32.h" 
#include "ImGui/imgui_impl_opengl3.h" 
#include "ImGui/imgui_impl_dx11.h" 

// Custom heander files
#include "OGL.h"
#include "Sphere.h"

// OpenGL header files
#include <gl/glew.h> 	// this header file must be included before gl/GL.h 
#include <gl/GL.h> 

#include "vmath.h" 
using namespace vmath; 

//OpenGL libraries
#pragma comment(lib, "glew32.lib") 
#pragma comment(lib, "opengl32.lib") 
#pragma comment(lib, "Sphere.lib") 

// Macros
#define WIN_WIDTH 800
#define WIN_HEIGHT 600

#define FBO_WIDTH 	1280 
#define FBO_HEIGHT 	720 

#define EXPOSURE	0.34f 	 
#define DECAY		0.96f 
#define DENSITY  	0.84f
#define WEIGHT  	0.58f 
#define NUM_SAMPLES 100 

// Godrays imgui runtime parameters
float gExposure = EXPOSURE;
float gDecay = DECAY;
float gDensity = DENSITY;
float gWeight = WEIGHT;
int   gNumSamples = NUM_SAMPLES;
bool  gAutoLightPos = true;
float gManualLightPos[2] = { 0.5f, 0.5f };

enum 
{
	AMC_ATTRIBUTE_POSITION = 0, 
	AMC_ATTRIBUTE_NORMAL, 
	AMC_ATTRIBUTE_ELEMENT, 
	AMC_ATTRIBUTE_COLOR, 
	AMC_ATTRIBUTE_TEXCOORD
}; 

// global function declarations
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM); 

// imgui related 
int initializeImGui(void); 
void displayImGui(void); 
void uninitializeImGui(void);  

// global variable declarations
BOOL gbFullScreen = FALSE;
HWND ghwnd = NULL;
DWORD dwstyle;
WINDOWPLACEMENT wpPrev;

int winWidth; 
int winHeight; 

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

// sphere related variables 
float sphere_vertices[1146];
float sphere_normals[1146];
float sphere_textures[764];
unsigned short sphere_elements[2280];
int gNumElements_sphere, gNumVertices_sphere; 

GLuint vao_sphere = 0; 
GLuint vbo_position_sphere = 0; 
GLuint vbo_normal_sphere = 0; 
GLuint vbo_element_sphere = 0; 

// cube related variables 
GLuint vao_cube = 0; 
GLuint vbo_position_cube = 0; 
GLuint vbo_color_cube = 0; 

float angleCube = 0; 

// quad related variables 
GLuint vao_quad = 0; 
GLuint vbo_position_quad = 0; 
GLuint vbo_texCoord_quad = 0; 

// shader related variables 
// pass1 -> BW / occlusion scene 
GLuint shaderProgramObjectPass1 = 0; 
GLuint mvpMatrixUniform_pass1 = 0; 
GLuint isLightUniform_pass1 = 0; 

// pass2 -> normal scene 
GLuint shaderProgramObjectPass2 = 0; 
GLuint mvpMatrixUniform_pass2 = 0; 

// pass3 -> god rays shader 
GLuint shaderProgramObjectPass3 = 0; 
GLuint exposureUniform_pass3 = 0; 
GLuint decayUniform_pass3 = 0; 
GLuint densityUniform_pass3 = 0; 
GLuint weightUniform_pass3 = 0; 
GLuint lightPositionOnScreenUniform_pass3 = 0; 
GLuint occlusionTextureUniform_pass3 = 0; 
GLuint numSamplesUniform_pass3 = 0; 

GLfloat lightPositionOnScreen[] = {0.5f, 0.5f}; 

// pass4 -> final composite shader 
GLuint shaderProgramObjectPass4 = 0; 
GLuint sceneTextureSamplerUniform_pass4 = 0; 
GLuint godRaysTextureSamplerUniform_pass4 = 0; 
GLuint godRaysStrengthUniform_pass4 = 0; 

// quad shader 
GLuint shaderProgramObjectQuad = 0; 
GLuint mvpMatrixUniform_quad = 0; 
GLuint textureSamplerUniform_quad = 0; 

// fbo related variables 
GLuint fbo_scene = 0; 
GLuint rbo_scene = 0; 
GLuint texture_fbo_scene = 0; 

GLuint fbo_occlusion = 0; 
GLuint rbo_occlusion = 0; 
GLuint texture_fbo_occlusion = 0; 

GLuint fbo_godrays = 0; 
GLuint rbo_godrays = 0; 
GLuint texture_fbo_godrays = 0; 

// matrix variables 
mat4 perspectiveProjectionMatrix; 
mat4 perspectiveProjectionMatrix_pass1 = 0; 
mat4 perspectiveProjectionMatrix_pass2 = 0; 

// full screen quad -> quad for pass3 
GLuint vao_fullScreenQuad = 0; 
GLuint vbo_position_fullScreenQuad = 0; 
GLuint vbo_texCoord_fullScreenQuad = 0; 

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

				displayImGui(); 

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

	if (ImGui_ImplWin32_WndProcHandler(hwnd, iMsg, wParam, lParam))
	{
		return true;
	}

	// code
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

				/*
				SWP_NOZORDER(SWP - Set Window Postion) -> do not set Z order, we have set to top using HWND_TOP

				SWP_FRAMECHANGED sends a message internally calls WM_NCCALSIZE(Window Message Non Client Area Calculate Sizes)
					Client Area is the window part between borders & caption bar. Non-Client Area is the caption bar containing system menu & min/max boxes.
				*/
			}
		}

		// ShowCursor(FALSE); // Optional step : If upon Full Screen, should the cursor be displayed
	}
	else
	{
		SetWindowPlacement(ghwnd, &wpPrev);
		SetWindowLong(ghwnd, GWL_STYLE, dwstyle | WS_OVERLAPPED); // '|' adds style , '~' removes style
		SetWindowPos(ghwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOOWNERZORDER | SWP_NOZORDER | SWP_FRAMECHANGED);
		/*
		SWP_NOMOVE - Do not move as SetWindowPlacement as already set the position
		SWP_NOSIZE - Do not resize
		SWP_NOOWNERZORDER - Do not let Owner make changes
		*/

		// ShowCursor(TRUE);
	}
}

int initialize(void)
{
	// function declarations 
	void resize(int, int);
	void uninitialize(void); 
	void initializePass2Shaders(void); 
	void initializePass1Shaders(void); 
	void initializePass3Shaders(void); 
	void initializePass4Shaders(void); 
	void initializeQuadShaders(void); 
	void initSphere(void); 
	void initCube(void); 
	void initQuad(void); 
	void initFullScreenQuad(void);  
	BOOL createAndPrepareFBOForDrawing(GLuint textureWidth, GLuint textureHeight, GLuint* pfbo, GLuint* prbo, GLuint* pfboTexture); 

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

	initializePass1Shaders(); 
	initializePass2Shaders(); 
	initializePass3Shaders(); 
	initializePass4Shaders(); 
	initializeQuadShaders(); 
	initFullScreenQuad(); 
	initSphere(); 
	initCube(); 
	initQuad(); 

	initializeImGui(); 

	if(createAndPrepareFBOForDrawing(GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), &fbo_occlusion, &rbo_occlusion, &texture_fbo_occlusion) == FALSE) 
	{
		fprintf(gpFile, "fbo_occlusion creation failed\n"); 
		return (-6); 
	}  
	else 
	{
		fprintf(gpFile, "occlusion fbo texture succesfully created\n"); 
	} 
	createAndPrepareFBOForDrawing(GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), &fbo_scene, &rbo_scene, &texture_fbo_scene); 
	createAndPrepareFBOForDrawing(GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), &fbo_godrays, &rbo_godrays, &texture_fbo_godrays); 

	// depth related code 
	glClearDepth(1.0f); 
	glEnable(GL_DEPTH_TEST); 
	glDepthFunc(GL_LEQUAL); 

	// Instruct OpenGl to choose the colour to clear the screen
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

	perspectiveProjectionMatrix = mat4::identity(); /* analogous to glLoadIndentity() in FFP */

	// Warmup resize
	resize(WIN_WIDTH, WIN_HEIGHT);
		
	return (0);
}

BOOL createAndPrepareFBOForDrawing(GLuint textureWidth, GLuint textureHeight, GLuint* pfbo, GLuint* prbo, GLuint* pfboTexture) 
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

	// (2) Create new framebuffer for our sphere  
	glGenFramebuffers(1, pfbo); 

	// (3) Bind newly created framebuffer 
	glBindFramebuffer(GL_FRAMEBUFFER, *pfbo); 

	// (4) Create render buffer as placeholder of depth buffer for our framebuffer 
	glGenRenderbuffers(1, prbo); 

	// (5) Bind with this newly created renderbuffer 
	glBindRenderbuffer(GL_RENDERBUFFER, *prbo); 

	// (6) Give specific storage to this renderbuffer, so depth needed for sphere will reside here 
	glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, textureWidth, textureHeight); 
	
	// (7) Create an empty but full-capable and compatible texture for our incoming sphere 
	glGenTextures(1, pfboTexture); 
	glBindTexture(GL_TEXTURE_2D, *pfboTexture); 

	// (8) to create full-featured texture, give appropriate parameters to texture 
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); 
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); 
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); 
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); 
	
	// (9) Now create this texture for our fbo 
   glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, textureWidth, textureHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL); 
    
	
	// (10) generate texture mipmaps 
	glGenerateMipmap(GL_TEXTURE_2D);  

	// (11) Give above empty texture to framebuffer 
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, *pfboTexture, 0); 
	
	// (12) attach previously created depth renderbuffer to our framebuffer 
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, *prbo); 
	
	// (13) Check wether our framebuffer is complete or not 
	if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) 
	{
		fprintf(gpFile, "FBO creation incomplete\n"); 
		return (FALSE); 	
	} 
	
	glBindRenderbuffer(GL_RENDERBUFFER, 0); 

	// (14) Bind with newly created framebuffer for now, we will use it in future when needed. 
	glBindFramebuffer(GL_FRAMEBUFFER, 0); 

	return (TRUE); 
}  

void initializePass1Shaders(void) 
{
	// function declarations 
	void uninitialize(void); 

	// code 
	// ================= vertex shader ======================= 
	// 1) Write the shader source code 
	const GLchar* vertexShaderSourceCode = 
	"#version 460 core\n" \

	"in vec4 aPosition;\n" \
	
	"uniform mat4 uMVPMatrix;\n" \
	
	"void main(void) \n" \
	"{\n" \
	"gl_Position = uMVPMatrix * aPosition;\n" \
	"}\n"; 

	// 2) Create the shader object  
	GLuint vertexShaderObject = glCreateShader(GL_VERTEX_SHADER); 

	// 3) Give shader source code to shader object 
	glShaderSource(vertexShaderObject, 1, (const GLchar**)&vertexShaderSourceCode, NULL); 

	// 4) Compile the shader programmatically 
	glCompileShader(vertexShaderObject); 

	// 5) Do shader compilation error checking 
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
	"out vec4 FragColor;\n" \
	"uniform int uIsLight;\n" \
	"void main(void)\n" \
	"{\n" \
	"if(uIsLight == 1)\n" \
	"FragColor = vec4(vec3(1.0f), 1.0f);\n" \
	"else\n" \
	"FragColor = vec4(vec3(0.0f), 1.0f);\n" \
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
	shaderProgramObjectPass1 = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(shaderProgramObjectPass1, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(shaderProgramObjectPass1, AMC_ATTRIBUTE_POSITION, "aPosition"); 

	glAttachShader(shaderProgramObjectPass1, fragmentShaderObject); 

	// 3) tell to link shader objects to shader program objects 
	glLinkProgram(shaderProgramObjectPass1); 

	// 4) check for link error log 
	status = 0; 
	infoLogLength = 0; 
	szInfoLog = 0; 
	glGetProgramiv(shaderProgramObjectPass1, GL_LINK_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetProgramiv(shaderProgramObjectPass1, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetProgramInfoLog(shaderProgramObjectPass1, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "shader program object = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 

	// ----- SENDING DATA INTO UNIFORM ---------- 
	// get the required uniform location from shader 
	mvpMatrixUniform_pass1 = glGetUniformLocation(shaderProgramObjectPass1, "uMVPMatrix"); 
	isLightUniform_pass1 = glGetUniformLocation(shaderProgramObjectPass1, "uIsLight"); 

	perspectiveProjectionMatrix_pass1 = mat4::identity(); 
} 

void initializePass2Shaders(void) 
{
	// function declarations 
	void uninitialize(void); 

	// code 
	// ================= vertex shader ======================= 
	// 1) Write the shader source code 
	const GLchar* vertexShaderSourceCode = 
	"#version 460 core\n" \

	"in vec4 aPosition;\n" \
	"in vec3 aColor;\n" \
	
	"uniform mat4 uMVPMatrix;\n" \
	
	"out vec3 out_color;\n" \
	
	"void main(void) \n" \
	"{\n" \
	"out_color = aColor;\n" \
	"gl_Position = uMVPMatrix * aPosition;\n" \
	"}\n"; 

	// 2) Create the shader object  
	GLuint vertexShaderObject = glCreateShader(GL_VERTEX_SHADER); 

	// 3) Give shader source code to shader object 
	glShaderSource(vertexShaderObject, 1, (const GLchar**)&vertexShaderSourceCode, NULL); 

	// 4) Compile the shader programmatically 
	glCompileShader(vertexShaderObject); 

	// 5) Do shader compilation error checking 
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
	"out vec4 FragColor;\n" \
	"in vec3 out_color;\n" \
	"void main(void)\n" \
	"{\n" \
	"FragColor = vec4(out_color, 1.0f);\n" \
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
	shaderProgramObjectPass2 = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(shaderProgramObjectPass2, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(shaderProgramObjectPass2, AMC_ATTRIBUTE_POSITION, "aPosition"); 
	glBindAttribLocation(shaderProgramObjectPass2, AMC_ATTRIBUTE_COLOR, "aColor"); 

	glAttachShader(shaderProgramObjectPass2, fragmentShaderObject); 

	// 3) tell to link shader objects to shader program objects 
	glLinkProgram(shaderProgramObjectPass2); 

	// 4) check for link error log 
	status = 0; 
	infoLogLength = 0; 
	szInfoLog = 0; 
	glGetProgramiv(shaderProgramObjectPass2, GL_LINK_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetProgramiv(shaderProgramObjectPass2, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetProgramInfoLog(shaderProgramObjectPass2, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "shader program object = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 

	// ----- SENDING DATA INTO UNIFORM ---------- 
	// get the required uniform location from shader 
	mvpMatrixUniform_pass2 = glGetUniformLocation(shaderProgramObjectPass2, "uMVPMatrix"); 

	perspectiveProjectionMatrix_pass2 = mat4::identity(); 
} 

void initializePass3Shaders(void) 
{
	// function declarations 
	void uninitialize(void); 

	// code 
	// ================= vertex shader ======================= 
	// 1) Write the shader source code 
	const GLchar* vertexShaderSourceCode = 
	"#version 460 core\n" \

	"in vec2 aPosition;\n" \
	"in vec2 aTexCoord;\n" \

	"out vec2 out_texCoord;\n" \
	
	"void main(void) \n" \
	"{\n" \
	"out_texCoord = aTexCoord;\n" \
	"gl_Position = vec4(aPosition, 0.0f, 1.0f);\n" \
	"}\n"; 

	// 2) Create the shader object  
	GLuint vertexShaderObject = glCreateShader(GL_VERTEX_SHADER); 

	// 3) Give shader source code to shader object 
	glShaderSource(vertexShaderObject, 1, (const GLchar**)&vertexShaderSourceCode, NULL); 

	// 4) Compile the shader programmatically 
	glCompileShader(vertexShaderObject); 

	// 5) Do shader compilation error checking 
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

	"out vec4 FragColor;\n" \

	"uniform float uExposure;\n" \
	"uniform float uDecay;\n" \
	"uniform float uDensity;\n" \
	"uniform float uWeight;\n" \
	"uniform vec2 uLightPositionOnScreen;\n" \
	"uniform sampler2D uOcclusionTextureSampler;\n" \
	"uniform int uNumSamples;\n" \

	"void main(void)\n" \
	"{\n" \
	"	vec2 deltaTexCoord = vec2(out_texCoord - uLightPositionOnScreen);\n" \
	"	vec2 currentTexCoord = out_texCoord;\n" \
	"	deltaTexCoord *= 1.0 / float(uNumSamples) * uDensity;\n" \
	"	float illuminationDecay = 1.0f;\n" \

	"	vec4 color = vec4(0.0f);\n" \
	"	for(int i = 0; i < uNumSamples; ++i) {\n" \
	"		currentTexCoord -= deltaTexCoord;\n" \
	"		vec4 currentSample = texture(uOcclusionTextureSampler, currentTexCoord);\n" \
	"		currentSample *= illuminationDecay * uWeight;\n" \
	
	"		color = color + currentSample;\n" \
	"		illuminationDecay *= uDecay;\n" \
	"	}\n" \

	"	color *= uExposure;\n" \
	"	FragColor = vec4(color);\n" \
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
	shaderProgramObjectPass3 = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(shaderProgramObjectPass3, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(shaderProgramObjectPass3, AMC_ATTRIBUTE_POSITION, "aPosition"); 
	glBindAttribLocation(shaderProgramObjectPass3, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord"); 

	glAttachShader(shaderProgramObjectPass3, fragmentShaderObject); 

	// 3) tell to link shader objects to shader program objects 
	glLinkProgram(shaderProgramObjectPass3); 

	// 4) check for link error log 
	status = 0; 
	infoLogLength = 0; 
	szInfoLog = 0; 
	glGetProgramiv(shaderProgramObjectPass3, GL_LINK_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetProgramiv(shaderProgramObjectPass3, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetProgramInfoLog(shaderProgramObjectPass3, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "shader program object = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 

	// ----- SENDING DATA INTO UNIFORM ---------- 
	// get the required uniform location from shader 
	exposureUniform_pass3 = glGetUniformLocation(shaderProgramObjectPass3, "uExposure"); 
	decayUniform_pass3 = glGetUniformLocation(shaderProgramObjectPass3, "uDecay"); 
	densityUniform_pass3 = glGetUniformLocation(shaderProgramObjectPass3, "uDensity"); 
	weightUniform_pass3 = glGetUniformLocation(shaderProgramObjectPass3, "uWeight"); 
	lightPositionOnScreenUniform_pass3 = glGetUniformLocation(shaderProgramObjectPass3, "uLightPositionOnScreen"); 
	occlusionTextureUniform_pass3 = glGetUniformLocation(shaderProgramObjectPass3, "uOcclusionTextureSampler"); 
	numSamplesUniform_pass3 = glGetUniformLocation(shaderProgramObjectPass3, "uNumSamples"); 
} 

void initializePass4Shaders(void) 
{
	// function declarations 
	void uninitialize(void); 

	// code 
	// ================= vertex shader ======================= 
	// 1) Write the shader source code 
	const GLchar* vertexShaderSourceCode = 
	"#version 460 core\n" \

	"in vec2 aPosition;\n" \
	"in vec2 aTexCoord;\n" \

	"out vec2 out_texCoord;\n" \
	
	"void main(void) \n" \
	"{\n" \
		"out_texCoord = aTexCoord;\n" \
		"gl_Position = vec4(aPosition, 0.0f, 1.0f);\n" \
	"}\n"; 

	// 2) Create the shader object  
	GLuint vertexShaderObject = glCreateShader(GL_VERTEX_SHADER); 

	// 3) Give shader source code to shader object 
	glShaderSource(vertexShaderObject, 1, (const GLchar**)&vertexShaderSourceCode, NULL); 

	// 4) Compile the shader programmatically 
	glCompileShader(vertexShaderObject); 

	// 5) Do shader compilation error checking 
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

	"out vec4 FragColor;\n" \

	"in vec2 out_texCoord;\n" \
	
	"uniform sampler2D uSceneTextureSampler;\n" \
	"uniform sampler2D uGodRaysTextureSampler;\n" \
	"uniform float uGodRaysStrength;\n" \
	
	"void main() {\n" \
		/* sample both textures */
		"vec3 sceneColor = texture(uSceneTextureSampler, out_texCoord).rgb;\n" \
		"vec3 godRays = texture(uGodRaysTextureSampler, out_texCoord).rgb;\n" \
		
		/* addittive blending */
		"vec3 finalColor = sceneColor + godRays * uGodRaysStrength;\n" \
		"FragColor = vec4(finalColor, 1.0);\n" \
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
	shaderProgramObjectPass4 = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(shaderProgramObjectPass4, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(shaderProgramObjectPass4, AMC_ATTRIBUTE_POSITION, "aPosition"); 
	glBindAttribLocation(shaderProgramObjectPass4, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord"); 

	glAttachShader(shaderProgramObjectPass4, fragmentShaderObject); 

	// 3) tell to link shader objects to shader program objects 
	glLinkProgram(shaderProgramObjectPass4); 

	// 4) check for link error log 
	status = 0; 
	infoLogLength = 0; 
	szInfoLog = 0; 
	glGetProgramiv(shaderProgramObjectPass4, GL_LINK_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetProgramiv(shaderProgramObjectPass4, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetProgramInfoLog(shaderProgramObjectPass4, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "shader program object = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 

	// ----- SENDING DATA INTO UNIFORM ---------- 
	// get the required uniform location from shader 
	sceneTextureSamplerUniform_pass4 = glGetUniformLocation(shaderProgramObjectPass4, "uSceneTextureSampler"); 
	godRaysTextureSamplerUniform_pass4 = glGetUniformLocation(shaderProgramObjectPass4, "uGodRaysTextureSampler"); 
	godRaysStrengthUniform_pass4 = glGetUniformLocation(shaderProgramObjectPass4, "uGodRaysStrength"); 
} 

void initializeQuadShaders(void) 
{
	// function prototypes 
	void uninitialize(void); 

	// code 
	// 1) Write the shader source code 
	const GLchar* vertexShaderSourceCode = 
	"#version 460 core\n" \
	"in vec4 aPosition;\n" \
	"in vec2 aTexCoord;\n" \
	"out vec2 out_TexCoord;\n" \
	"uniform mat4 uMVPMatrix;\n" \
	"void main(void) \n" \
	"{\n" \
	"gl_Position = uMVPMatrix * aPosition;\n" \
	"out_TexCoord = aTexCoord;\n" \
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
	"in vec2 out_TexCoord;\n" \
	"uniform sampler2D uTextureSampler;"
	"out vec4 FragColor;" \
	"void main(void)\n" \
	"{\n" \
	"FragColor = texture(uTextureSampler, out_TexCoord);\n" \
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

	// ========================== create, attach, link shader program object =========================== 
	// 1) Create shader program object 
	shaderProgramObjectQuad = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(shaderProgramObjectQuad, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(shaderProgramObjectQuad, AMC_ATTRIBUTE_POSITION, "aPosition"); // address fixation 
	glBindAttribLocation(shaderProgramObjectQuad, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord"); 

	glAttachShader(shaderProgramObjectQuad, fragmentShaderObject); 

	// 3) tell to link shader objects to shader program objects 
	glLinkProgram(shaderProgramObjectQuad); 

	// 4) check for link error log 
	status = 0; 
	infoLogLength = 0; 
	szInfoLog = 0; 
	glGetProgramiv(shaderProgramObjectQuad, GL_LINK_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetProgramiv(shaderProgramObjectQuad, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetProgramInfoLog(shaderProgramObjectQuad, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "shader program object = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 

	// ----- SENDING DATA INTO UNIFORM ---------- 
	mvpMatrixUniform_quad = glGetUniformLocation(shaderProgramObjectQuad, "uMVPMatrix"); 
	textureSamplerUniform_quad = glGetUniformLocation(shaderProgramObjectQuad, "uTextureSampler"); 
} 

void initSphere(void) 
{
	// code 
	getSphereVertexData(sphere_vertices, sphere_normals, sphere_textures, sphere_elements);
    gNumVertices_sphere = getNumberOfSphereVertices();
    gNumElements_sphere = getNumberOfSphereElements();

	// vertex array object for arrays of vertex attributes 
	glGenVertexArrays(1, &vao_sphere); 
	glBindVertexArray(vao_sphere); 
	
	// position 
	glGenBuffers(1, &vbo_position_sphere);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_position_sphere);
    glBufferData(GL_ARRAY_BUFFER, sizeof(sphere_vertices), sphere_vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // normal vbo
    glGenBuffers(1, &vbo_normal_sphere);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_normal_sphere);
    glBufferData(GL_ARRAY_BUFFER, sizeof(sphere_normals), sphere_normals, GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_NORMAL, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_NORMAL);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // element vbo
    glGenBuffers(1, &vbo_element_sphere);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbo_element_sphere);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(sphere_elements), sphere_elements, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

	glBindVertexArray(0); 
} 

void initCube(void) 
{
	const GLfloat cube_position[] = 
	{
		// front
		1.0f,  1.0f,  1.0f, // top-right of front
		-1.0f,  1.0f,  1.0f, // top-left of front
		-1.0f, -1.0f,  1.0f, // bottom-left of front
		1.0f, -1.0f,  1.0f, // bottom-right of front

		// right
		1.0f,  1.0f, -1.0f, // top-right of right
		1.0f,  1.0f,  1.0f, // top-left of right
		1.0f, -1.0f,  1.0f, // bottom-left of right
		1.0f, -1.0f, -1.0f, // bottom-right of right

		// back
		1.0f,  1.0f, -1.0f, // top-right of back
		-1.0f,  1.0f, -1.0f, // top-left of back
		-1.0f, -1.0f, -1.0f, // bottom-left of back
		1.0f, -1.0f, -1.0f, // bottom-right of back

		// left
		-1.0f,  1.0f,  1.0f, // top-right of left
		-1.0f,  1.0f, -1.0f, // top-left of left
		-1.0f, -1.0f, -1.0f, // bottom-left of left
		-1.0f, -1.0f,  1.0f, // bottom-right of left

		// top
		1.0f,  1.0f, -1.0f, // top-right of top
		-1.0f,  1.0f, -1.0f, // top-left of top
		-1.0f,  1.0f,  1.0f, // bottom-left of top
		1.0f,  1.0f,  1.0f, // bottom-right of top

		// bottom
		1.0f, -1.0f,  1.0f, // top-right of bottom
		-1.0f, -1.0f,  1.0f, // top-left of bottom
		-1.0f, -1.0f, -1.0f, // bottom-left of bottom
		1.0f, -1.0f, -1.0f, // bottom-right of bottom
	}; 

	const GLfloat cube_color[] = {
		// front
		1.0f, 0.0f, 0.0f, // top-right of front
		1.0f, 0.0f, 0.0f, // top-left of front
		1.0f, 0.0f, 0.0f, // bottom-left of front
		1.0f, 0.0f, 0.0f, // bottom-right of front

		// right
		0.0f, 0.0f, 1.0f, // top-right of right
		0.0f, 0.0f, 1.0f, // top-left of right
		0.0f, 0.0f, 1.0f, // bottom-left of right
		0.0f, 0.0f, 1.0f, // bottom-right of right

		// back
		1.0f, 1.0f, 0.0f, // top-right of back
		1.0f, 1.0f, 0.0f, // top-left of back
		1.0f, 1.0f, 0.0f, // bottom-left of back
		1.0f, 1.0f, 0.0f, // bottom-right of back

		// left
		1.0f, 0.0f, 1.0f, // top-right of left
		1.0f, 0.0f, 1.0f, // top-left of left
		1.0f, 0.0f, 1.0f, // bottom-left of left
		1.0f, 0.0f, 1.0f, // bottom-right of left

		// top
		0.0f, 1.0f, 0.0f, // top-right of top
		0.0f, 1.0f, 0.0f, // top-left of top
		0.0f, 1.0f, 0.0f, // bottom-left of top
		0.0f, 1.0f, 0.0f, // bottom-right of top

		// bottom
		1.0f, 0.5f, 0.0f, // top-right of bottom
		1.0f, 0.5f, 0.0f, // top-left of bottom
		1.0f, 0.5f, 0.0f, // bottom-left of bottom
		1.0f, 0.5f, 0.0f, // bottom-right of bottom
	}; 

	// CUBE 
	glGenVertexArrays(1, &vao_cube); 
	glBindVertexArray(vao_cube); 
	
	// position  
	glGenBuffers(1, &vbo_position_cube); 
	glBindBuffer(GL_ARRAY_BUFFER, vbo_position_cube); 
		glBufferData(GL_ARRAY_BUFFER, sizeof(cube_position), cube_position, GL_STATIC_DRAW); 
		glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL); 
		glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION); 
	glBindBuffer(GL_ARRAY_BUFFER, 0); 

	// color 
	glGenBuffers(1, &vbo_color_cube); 
	glBindBuffer(GL_ARRAY_BUFFER, vbo_color_cube); 
		glBufferData(GL_ARRAY_BUFFER, sizeof(cube_color), cube_color, GL_STATIC_DRAW); 
		glVertexAttribPointer(AMC_ATTRIBUTE_COLOR, 3, GL_FLOAT, GL_FALSE, 0, NULL); 
		glEnableVertexAttribArray(AMC_ATTRIBUTE_COLOR); 
	glBindBuffer(GL_ARRAY_BUFFER, 0); 

	glBindVertexArray(0); 
} 

void initQuad(void) 
{
	// provide vertex position, color, normal, texCoord, etc... 
	const GLfloat rectangle_position[] = 
	{
		1.0f, 1.0f, 0.0f, 
		-1.0f, 1.0f, 0.0f, 
		-1.0f, -1.0f, 0.0f, 
		1.0f, -1.0f, 0.0f
	}; 

	const GLfloat rectangle_texCoords[] = 
	{
		1.0f, 1.0f, 
		0.0f, 1.0f, 
		0.0f, 0.0f, 
		1.0f, 0.0f
	}; 

	// RECTANGLE 
	glGenVertexArrays(1, &vao_quad); 
	glBindVertexArray(vao_quad); 
	
	// position  
	glGenBuffers(1, &vbo_position_quad); 
	glBindBuffer(GL_ARRAY_BUFFER, vbo_position_quad); 
		glBufferData(GL_ARRAY_BUFFER, sizeof(rectangle_position), rectangle_position, GL_STATIC_DRAW); 
		glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL); 
		glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION); 
	glBindBuffer(GL_ARRAY_BUFFER, 0); 

	// texcoord 
	glGenBuffers(1, &vbo_texCoord_quad); 
	glBindBuffer(GL_ARRAY_BUFFER, vbo_texCoord_quad); 
		glBufferData(GL_ARRAY_BUFFER, sizeof(rectangle_texCoords), rectangle_texCoords, GL_STATIC_DRAW); 
		glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GL_FLOAT, GL_FALSE, 0, NULL); 
		glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD); 
	glBindBuffer(GL_ARRAY_BUFFER, 0); 

	glBindVertexArray(0); 
} 

void initFullScreenQuad(void) 
{
	// Vertex data: position (x,y) and texture coordinates (u,v)
	const float quad_vertices[] = { 	
		-1.0f, 1.0f, 	
		-1.0f, -1.0f, 	
		1.0f, -1.0f, 	
		1.0f, 1.0f 
	};

	const float quad_texCoords[] = {
		0.0f, 1.0f, // top-left
		0.0f, 0.0f, // bottom-left
		1.0f, 0.0f, // bottom-right
		1.0f, 1.0f // top-right
	}; 

	// Generate buffers
	glGenVertexArrays(1, &vao_fullScreenQuad);
	glBindVertexArray(vao_fullScreenQuad);

	glGenBuffers(1, &vbo_position_fullScreenQuad);
	glBindBuffer(GL_ARRAY_BUFFER, vbo_position_fullScreenQuad);
	glBufferData(GL_ARRAY_BUFFER, sizeof(quad_vertices), quad_vertices, GL_STATIC_DRAW); 
	glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 2, GL_FLOAT, GL_FALSE, 0, NULL);
	glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
	
	glGenBuffers(1, &vbo_texCoord_fullScreenQuad);
	glBindBuffer(GL_ARRAY_BUFFER, vbo_texCoord_fullScreenQuad);
	glBufferData(GL_ARRAY_BUFFER, sizeof(quad_texCoords), quad_texCoords, GL_STATIC_DRAW); 
	glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GL_FLOAT, GL_FALSE, 0, NULL);
	glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD);
	glBindBuffer(GL_ARRAY_BUFFER, 0);

	glBindVertexArray(0);
} 

void renderFullScreenQuad(void) 
{
	glBindVertexArray(vao_fullScreenQuad);
	glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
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

void resize_pass1(int width, int height) 
{
	// code
	// If height accidentally becomes 0 or less, then make it 1
	if(height <= 0)
	{
		height = 1;
	}

	// Set the View port
	glViewport(0, 0, (GLsizei)(width), (GLsizei)(height)); 

	perspectiveProjectionMatrix_pass1 = vmath::perspective(
		45.0f, // fov 
		(GLfloat)width/(GLfloat)height, // aspect ratio 
		0.1f, // near 
		100.f // far  
	); 
} 

void resize_pass2(int width, int height) 
{
	// code
	// If height accidentally becomes 0 or less, then make it 1
	if(height <= 0)
	{
		height = 1;
	}

	// Set the View port
	glViewport(0, 0, (GLsizei)(width), (GLsizei)(height)); 

	perspectiveProjectionMatrix_pass2 = vmath::perspective(
		45.0f, // fov 
		(GLfloat)width/(GLfloat)height, // aspect ratio 
		0.1f, // near 
		100.f // far  
	); 
} 

void resize_pass3(int width, int height) 
{
	// code
	// If height accidentally becomes 0 or less, then make it 1
	if(height <= 0)
	{
		height = 1;
	}

	// Set the View port
	glViewport(0, 0, (GLsizei)(width), (GLsizei)(height)); 
} 

void display(void)
{
	// function declarations 
	void renderSphere(void); 
	void renderCube(void); 
	void renderQuad(void); 
	void resize_pass1(int, int); 
	void resize_pass2(int, int); 
	void resize_pass3(int, int); 

	// code
	
	// ============= PASS 1 : OCCLUSION ===================== 	
	
	glBindFramebuffer(GL_FRAMEBUFFER, fbo_occlusion); 

	resize_pass1(FBO_WIDTH, FBO_HEIGHT); 

	glClearColor(0.0f, 0.0f, 0.0f, 1.0f); 
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	// ------ light source ------- 
	mat4 mvpMatrix = mat4::identity(); 
	mat4 translationMatrix = mat4::identity(); 
	vec3 lightWorldPosition = vec3(0.0f, 1.0f, -6.0f);
	translationMatrix = translate(lightWorldPosition[0], lightWorldPosition[1], lightWorldPosition[2]); 

	mat4 modelMatrix = mat4::identity(); 
	modelMatrix = translationMatrix; 

	mat4 viewMatrix = mat4::identity(); 

	mvpMatrix = perspectiveProjectionMatrix_pass1 * modelMatrix; 

	// calculate light position in screen space (NDC) - transform light origin (0,0,0) by MVP
	GLfloat clipX = mvpMatrix[0][3];
	GLfloat clipY = mvpMatrix[1][3];
	GLfloat clipZ = mvpMatrix[2][3];
	GLfloat clipW = mvpMatrix[3][3];
	
	lightPositionOnScreen[0] = (clipX / clipW) * 0.5f + 0.5f;
	lightPositionOnScreen[1] = (clipY / clipW) * 0.5f + 0.5f;

	glUseProgram(shaderProgramObjectPass1); 

	glUniformMatrix4fv(mvpMatrixUniform_pass1, 1, GL_FALSE, mvpMatrix); 
	glUniform1i(isLightUniform_pass1, 1); 

	renderSphere(); 

	// ------ Objects ------- 

	mvpMatrix = mat4::identity(); 
	translationMatrix = mat4::identity(); 
	translationMatrix = translate(0.0f, 0.0f, -3.0f); 

	mat4 scaleMatrix = scale(0.40f, 0.40f, 0.40f); 

	mat4 rotationMatrix = mat4::identity(); 
	mat4 rotationMatrixX = mat4::identity(); 
	rotationMatrixX = vmath::rotate(angleCube, 1.0f, 0.0f, 0.0f);
	mat4 rotationMatrixY = mat4::identity(); 
	rotationMatrixY = vmath::rotate(angleCube, 0.0f, 1.0f, 0.0f);
	mat4 rotationMatrixZ = mat4::identity(); 
	rotationMatrixZ = vmath::rotate(angleCube, 0.0f, 0.0f, 1.0f);
	rotationMatrix = rotationMatrixX * rotationMatrixY * rotationMatrixZ;

	modelMatrix = mat4::identity(); 
	modelMatrix = translationMatrix * scaleMatrix * rotationMatrix; 

	viewMatrix = mat4::identity(); 

	mvpMatrix = perspectiveProjectionMatrix_pass1 * modelMatrix; 

	glUniformMatrix4fv(mvpMatrixUniform_pass1, 1, GL_FALSE, mvpMatrix); 
	glUniform1i(isLightUniform_pass1, 0); 

	renderCube(); 

	glUseProgram(0); 

	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	// ==================== PASS 1 END ======================== 
	
	// =============== PASS 2 : NORMAL SCENE ======================

	glBindFramebuffer(GL_FRAMEBUFFER, fbo_scene); 

	resize_pass2(FBO_WIDTH, FBO_HEIGHT); 

	glClearColor(0.0f, 0.0f, 0.0f, 1.0f); 
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	// use light source sphere in normal scene with white color
	glUseProgram(shaderProgramObjectPass1);
	mvpMatrix = mat4::identity();
	translationMatrix = mat4::identity();
	translationMatrix = translate(lightWorldPosition[0], lightWorldPosition[1], lightWorldPosition[2]);
	modelMatrix = mat4::identity();
	modelMatrix = translationMatrix;
	mvpMatrix = perspectiveProjectionMatrix_pass2 * modelMatrix;
	
	glUniformMatrix4fv(mvpMatrixUniform_pass1, 1, GL_FALSE, mvpMatrix);
	glUniform1i(isLightUniform_pass1, 1);
	renderSphere();
	glUseProgram(0);

	// Render colored cube
	glUseProgram(shaderProgramObjectPass2);
	mvpMatrix = mat4::identity(); 
	translationMatrix = mat4::identity(); 
	translationMatrix = translate(0.0f, 0.0f, -3.0f); 

	scaleMatrix = scale(0.40f, 0.40f, 0.40f); 

	rotationMatrix = mat4::identity(); 
	rotationMatrixX = mat4::identity(); 
	rotationMatrixX = vmath::rotate(angleCube, 1.0f, 0.0f, 0.0f);
	rotationMatrixY = mat4::identity(); 
	rotationMatrixY = vmath::rotate(angleCube, 0.0f, 1.0f, 0.0f);
	rotationMatrixZ = mat4::identity(); 
	rotationMatrixZ = vmath::rotate(angleCube, 0.0f, 0.0f, 1.0f);
	rotationMatrix = rotationMatrixX * rotationMatrixY * rotationMatrixZ;

	modelMatrix = mat4::identity(); 
	modelMatrix = translationMatrix * scaleMatrix * rotationMatrix; 

	viewMatrix = mat4::identity(); 

	mvpMatrix = perspectiveProjectionMatrix_pass2 * modelMatrix; 

	glUniformMatrix4fv(mvpMatrixUniform_pass2, 1, GL_FALSE, mvpMatrix); 
	// glUniform1i(isLightUniform_pass1, 0); 

	renderCube(); 

	glUseProgram(0); 

	glBindFramebuffer(GL_FRAMEBUFFER, 0); 

	// ==================== PASS 2 END ====================== 

	// ================ PASS 3 : GOD RAYS ================== 

	glBindFramebuffer(GL_FRAMEBUFFER, fbo_godrays); 

	glDisable(GL_DEPTH_TEST);

	// resize_pass1(FBO_WIDTH, FBO_HEIGHT); 
	resize_pass3(FBO_WIDTH, FBO_HEIGHT); 

	glClearColor(0.0f, 0.0f, 0.0f, 1.0f); 
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	glUseProgram(shaderProgramObjectPass3); 

	glUniform1f(exposureUniform_pass3, gExposure);
	glUniform1f(decayUniform_pass3, gDecay);
	glUniform1f(densityUniform_pass3, gDensity);
	glUniform1f(weightUniform_pass3, gWeight);
	if (gAutoLightPos) {
		glUniform2fv(lightPositionOnScreenUniform_pass3, 1, lightPositionOnScreen);
	} else {
		glUniform2fv(lightPositionOnScreenUniform_pass3, 1, gManualLightPos);
	}
	glUniform1i(numSamplesUniform_pass3, gNumSamples); 
	
	glUniform1i(occlusionTextureUniform_pass3, 0); 

	glActiveTexture(GL_TEXTURE0); 
	glBindTexture(GL_TEXTURE_2D, texture_fbo_occlusion); 
	renderFullScreenQuad(); 
	glBindTexture(GL_TEXTURE_2D, 0); 
	
	glUseProgram(0); 

	glBindFramebuffer(GL_FRAMEBUFFER, 0); 

	glEnable(GL_DEPTH_TEST);

	// ==================== PASS 3 END ====================== 

	// ============== PASS 4 : FINAL COMPOSITE ==================

	resize(winWidth, winHeight); 

	glClearColor(0.0f, 0.0f, 0.0f, 1.0f); 
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	glUseProgram(shaderProgramObjectPass4); 

	glUniform1i(sceneTextureSamplerUniform_pass4, 0); 
	glUniform1i(godRaysTextureSamplerUniform_pass4, 1); 
	glUniform1f(godRaysStrengthUniform_pass4, 1.0f); 

	glActiveTexture(GL_TEXTURE0); 
	glBindTexture(GL_TEXTURE_2D, texture_fbo_scene); 
	glActiveTexture(GL_TEXTURE1); 
	glBindTexture(GL_TEXTURE_2D, texture_fbo_godrays); 
	renderFullScreenQuad(); 
	glBindTexture(GL_TEXTURE_2D, 0); 
	
	glUseProgram(0); 

	// ================== PASS 4 END ======================

	// =================== TESTING ON QUAD ======================= 
	/*
	// glUseProgram(shaderProgramObjectQuad); 
	
	// resize(winWidth, winHeight); 

	// glClearColor(0.1f, 0.1f, 0.1f, 1.0f); 
	// glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	// mvpMatrix = mat4::identity(); 
	// translationMatrix = mat4::identity(); 
	// translationMatrix = translate(0.0f, 0.0f, -3.0f); 

	// modelMatrix = mat4::identity(); 
	// modelMatrix = translationMatrix; 

	// viewMatrix = mat4::identity(); 

	// mvpMatrix = perspectiveProjectionMatrix * modelMatrix; 

	// glUniformMatrix4fv(mvpMatrixUniform_quad, 1, GL_FALSE, mvpMatrix); 

	// glActiveTexture(GL_TEXTURE0); 
	// glBindTexture(GL_TEXTURE_2D, texture_fbo_godrays); 
	// glUniform1i(textureSamplerUniform_quad, 0); 
	// renderQuad(); 
	// renderCube(); 

	glUseProgram(0);
	*/ 
	// =================================================== 

	ImGui::Render(); 
	ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData()); 


	// Swap the buffers
	SwapBuffers(ghdc);
}

void renderSphere(void) 
{
	glBindVertexArray(vao_sphere); 
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbo_element_sphere); 
	glDrawElements(GL_TRIANGLES, gNumElements_sphere, GL_UNSIGNED_SHORT, 0); 
	glBindVertexArray(0); 
} 

void renderCube(void) 
{
	glBindVertexArray(vao_cube); 
	glDrawArrays(GL_TRIANGLE_FAN, 0, 4); 
	glDrawArrays(GL_TRIANGLE_FAN, 4, 4); 
	glDrawArrays(GL_TRIANGLE_FAN, 8, 4); 
	glDrawArrays(GL_TRIANGLE_FAN, 12, 4); 
	glDrawArrays(GL_TRIANGLE_FAN, 16, 4); 
	glDrawArrays(GL_TRIANGLE_FAN, 20, 4); 
	glBindVertexArray(0); 
} 

void renderQuad(void) 
{
	// code 
	glBindVertexArray(vao_quad); 
	glDrawArrays(GL_TRIANGLE_FAN, 0, 4); 
	glBindVertexArray(0); 
} 

void update(void)
{
	// code
	angleCube = angleCube - 0.4f;

	if (angleCube >= 360.0f)
	{
		angleCube = angleCube + 360.0f;
	}
}

void uninitialize(void)
{
	
	// function declarations
	void toggleFullScreen(void);

	// code

	// If iser is exiting FullScreen, then restore screen/window
	if ( gbFullScreen == TRUE)
	{
		toggleFullScreen();
	}
	gbFullScreen = FALSE;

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

void uninitializePass1Shaders(void) 
{
	// code 
	if(shaderProgramObjectPass1) 
	{
		glUseProgram(shaderProgramObjectPass1); 
		
		GLint numShaders; 
		glGetProgramiv(shaderProgramObjectPass1, GL_ATTACHED_SHADERS, &numShaders); 
		if(numShaders > 0) 
		{
			GLuint* pShaders = (GLuint*)malloc(numShaders * sizeof(GLuint)); 
			if(pShaders != NULL) 
			{
				glGetAttachedShaders(shaderProgramObjectPass1, numShaders, NULL, pShaders);
				
				for(GLint i = 0; i < numShaders; ++i) 
				{
					glDetachShader(shaderProgramObjectPass1, pShaders[i]); 
					glDeleteShader(pShaders[i]); 
					pShaders[i] = 0; 
				}

				free(pShaders); 
				pShaders = 0; 
			}
		}

		glUseProgram(0); 
		glDeleteProgram(shaderProgramObjectPass1); 
		shaderProgramObjectPass1 = 0;   
	}
} 

void uninitializePass2Shaders(void) 
{
	// code 
	if(shaderProgramObjectPass2) 
	{
		glUseProgram(shaderProgramObjectPass2); 
		
		GLint numShaders; 
		glGetProgramiv(shaderProgramObjectPass2, GL_ATTACHED_SHADERS, &numShaders); 
		if(numShaders > 0) 
		{
			GLuint* pShaders = (GLuint*)malloc(numShaders * sizeof(GLuint)); 
			if(pShaders != NULL) 
			{
				glGetAttachedShaders(shaderProgramObjectPass2, numShaders, NULL, pShaders);
				
				for(GLint i = 0; i < numShaders; ++i) 
				{
					glDetachShader(shaderProgramObjectPass2, pShaders[i]); 
					glDeleteShader(pShaders[i]); 
					pShaders[i] = 0; 
				}

				free(pShaders); 
				pShaders = 0; 
			}
		}

		glUseProgram(0); 
		glDeleteProgram(shaderProgramObjectPass2);   
		shaderProgramObjectPass2 = 0; 
	}
} 

void uninitializeFullScreenQuad(void) 
{
		// free vbo 
	if(vbo_texCoord_fullScreenQuad) 
	{
		glDeleteBuffers(1, &vbo_texCoord_fullScreenQuad); 
		vbo_texCoord_fullScreenQuad = 0; 
	}
	if(vbo_position_fullScreenQuad) 
	{
		glDeleteBuffers(1, &vbo_position_fullScreenQuad); 
		vbo_position_fullScreenQuad = 0; 
	}

	if(vao_fullScreenQuad) 
	{
		glDeleteVertexArrays(1, &vao_fullScreenQuad); 
		vao_fullScreenQuad = 0; 
	} 
} 

/*--------------------------------------------------------------------------------*/ 

// IMGUI RELATED 
static bool isInitialized = false; 

int initializeImGui(void) 
{
    if(isInitialized == false) 
    {
        IMGUI_CHECKVERSION(); 
        ImGui::CreateContext(); 
        ImGui_ImplWin32_Init(ghwnd); 
        ImGui_ImplOpenGL3_Init(); 

        isInitialized = true; 
    } 

	return (0); 
} 

void displayImGui(void) 
{
	ImGui_ImplWin32_NewFrame(); 
	ImGui_ImplOpenGL3_NewFrame(); 
	ImGui::NewFrame(); 
	ImGui::Begin("ImGui template"); 
	{
    ImGui::Text("Post-process");
    ImGui::SliderFloat("Exposure", &gExposure, 0.0f, 2.0f);
    ImGui::SliderFloat("Decay",    &gDecay,    0.0f, 1.0f);
    ImGui::SliderFloat("Density",  &gDensity,  0.0f, 5.0f);
    ImGui::SliderFloat("Weight",   &gWeight,   0.0f, 2.0f);

    ImGui::Separator();
    ImGui::Text("Sampling");
    ImGui::SliderInt("NumSamples", &gNumSamples, 1, 200);

    ImGui::Separator();
    ImGui::Text("Light Position");
    ImGui::Checkbox("Auto Calculate", &gAutoLightPos);
    if (gAutoLightPos) {
        ImGui::Text("Screen Pos: (%.3f, %.3f)", lightPositionOnScreen[0], lightPositionOnScreen[1]);
    } else {
        ImGui::DragFloat2("Manual Pos", gManualLightPos, 0.01f, 0.0f, 1.0f, "%.3f");
    }

	} 
	ImGui::End(); 
} 

void uninitializeImGui(void) 
{
    if(isInitialized) 
    {
        ImGui_ImplOpenGL3_Shutdown(); 
        ImGui_ImplWin32_Shutdown(); 
        ImGui::DestroyContext(); 

        isInitialized = false; 
    } 
} 