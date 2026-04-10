// Win32 headers
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

// OpenGL header files
#include <gl/glew.h> 	// this header file must be included before gl/GL.h 
#include <gl/GL.h> 

// Custom heander files
#include "OGL.h"
#include "imgui_manager.hpp" 

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "vmath.h" 
using namespace vmath; 

//OpenGL libraries
#pragma comment(lib, "glew32.lib") 
#pragma comment(lib, "opengl32.lib") 

// Macros
#define WIN_WIDTH 800
#define WIN_HEIGHT 600

typedef struct Texture
{
    unsigned int id;
    int width;
    int height;
    int components;
} Texture;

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

// shader related variables 
GLuint shaderProgramObject; 

enum 
{
	AMC_ATTRIBUTE_POSITION = 0, 
	AMC_ATTRIBUTE_COLOR, 
	AMC_ATTRIBUTE_NORMAL, 
	AMC_ATTRIBUTE_TEXCOORD,  
	AMC_ATTRIBUTE_ELEMENT, 
	AMC_ATTRIBUTE_TANGENT
}; 

// ---------------------------------

// cube related variables 
GLuint vao_cube = 0; 
GLuint vbo_cube = 0; 

// ---------------------------------

GLuint modelMatrixUniform = 0; 
GLuint modelViewMatrixUniform = 0; 
GLuint projectionMatrixUniform = 0; 

GLuint viewPositionUniform = 0; 

GLuint lightPositionUniform = 0; 
GLuint laUniform = 0;
GLuint ldUniform = 0;
GLuint lsUniform = 0;
GLuint materialShininessUniform = 0;

GLuint kaUniform = 0;
GLuint kdUniform = 0;
GLuint ksUniform = 0;

GLuint colorTextureSamplerUniform = 0; 
GLuint normalMapTextureSamplerUniform = 0; 
GLuint depthMapTextureSamplerUniform = 0; 

GLuint normalMappingEnableUniform = 0; 
GLuint parallaxMappingEnableUniform = 0; 

GLuint depthScaleUniform = 0; 
GLuint precisionLevelUniform = 0; 

mat4 perspectiveProjectionMatrix;

// ---------------------------------

// lights
GLfloat lightAmbient[] = {0.1f, 0.1f, 0.1f, 1.0}; 
GLfloat lightDiffuse[] = {1.0f, 1.0f, 1.0f, 1.0f}; // white  
GLfloat lightSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f};
GLfloat lightPosition[] = {100.0f, 100.0f, 100.0f, 1.0f}; 
// material 
GLfloat materialAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f}; 
GLfloat materialDiffuse[] = {1.0f, 1.0f, 1.0f, 1.0f}; 
GLfloat materialSpecular[] = {0.7f, 0.7f, 0.7f, 1.0f}; 
GLfloat materialShininess = 128.0f; 

GLfloat textureDepth_ParallaxMapping = 0.05f; 
// GLint precisionLevel_ParallaxMapping = 1; 

// texture related variables 
Texture normalMapTexture; 
Texture colorTexture; 
Texture depthTexture; 
bool bNormalMapping = false; 
bool bParallaxMapping = false; 

// animation related variables 
GLfloat angleCubeX = 165.0f; 
GLfloat angleCubeY = 165.0f; 
GLfloat angleCubeZ = 165.0f; 

float camX, camY, camZ=5.0; 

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
	void uninitialize(void); 
	Texture loadTexture(const char *fileName, BOOL bFlipImage); 

	void initCube(void); 
	void initShaderProgram(void); 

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
	
	initShaderProgram(); 
	initCube(); 

	// depth related code 
	glClearDepth(1.0f); 
	glEnable(GL_DEPTH_TEST); 
	glDepthFunc(GL_LEQUAL); 

	// Instruct OpenGl to choose the colour to clear the screen 
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

	// initialize ImGUI 
	if (ImGuiManager::IsEnabled() && !ImGuiManager::Initialize(ghwnd))
	{
		fprintf(gpFile, "ImGui initialization failed\n");
		return (-1);
	}

	perspectiveProjectionMatrix = mat4::identity(); 

	colorTexture = loadTexture("wallDiffuseMap.png", FALSE); 
	normalMapTexture = loadTexture("wallNormalMap.png", FALSE); 
	depthTexture = loadTexture("wallDepthMap.png", FALSE); 

	// Warmup resize
	resize(WIN_WIDTH, WIN_HEIGHT);
		
	return (0);
} 

Texture loadTexture(const char *fileName, BOOL bFlipImage)
{
	// function declarations 
	void uninitialize(void); 

    // local variables
    Texture texture;
    unsigned char *pData = NULL;

    stbi_set_flip_vertically_on_load((bFlipImage == TRUE) ? 1 : 0);

    pData = stbi_load(fileName, &texture.width, &texture.height, &texture.components, 0);
    if (pData == NULL)
    {
        fprintf(gpFile, "load texture failed to load %s\n", fileName);
        uninitialize();
        exit(EXIT_FAILURE);
    }

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glGenTextures(1, &texture.id);
    glBindTexture(GL_TEXTURE_2D, texture.id);
    {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

        GLenum format;
        switch (texture.components) 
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
        glTexImage2D(GL_TEXTURE_2D, 0, format, texture.width, texture.height, 0, format, GL_UNSIGNED_BYTE, pData);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    glBindTexture(GL_TEXTURE_2D, 0);

    stbi_image_free(pData);
    pData = NULL;

    stbi_set_flip_vertically_on_load(0);
    return (texture);
}

void initCube(void) 
{
	// ====================== CUBE ========================== 
	const GLfloat cube_PCNT[] =
	{
		// front
		// position				// color			 // normals				// texcoords	// tangent 
		1.0f,  1.0f,  1.0f,		1.0f, 0.0f, 0.0f,	 0.0f,  0.0f,  1.0f,	1.0f, 1.0f,		1.0f, 0.0f, 0.0f, 
		-1.0f,  1.0f,  1.0f,	1.0f, 0.0f, 0.0f,	 0.0f,  0.0f,  1.0f,	0.0f, 1.0f,		1.0f, 0.0f, 0.0f, 
		-1.0f, -1.0f,  1.0f,	1.0f, 0.0f, 0.0f,	 0.0f,  0.0f,  1.0f,	0.0f, 0.0f,		1.0f, 0.0f, 0.0f, 
		1.0f, -1.0f,  1.0f,		1.0f, 0.0f, 0.0f,	 0.0f,  0.0f,  1.0f,	1.0f, 0.0f,		1.0f, 0.0f, 0.0f, 
							
		// right			 
		// position				// color			 // normals				// texcoords	// tangent 
		1.0f,  1.0f, -1.0f,		0.0f, 0.0f, 1.0f,	 1.0f,  0.0f,  0.0f,	1.0f, 1.0f,		0.0f, 0.0f, -1.0f, 
		1.0f,  1.0f,  1.0f,		0.0f, 0.0f, 1.0f,	 1.0f,  0.0f,  0.0f,	0.0f, 1.0f,		0.0f, 0.0f, -1.0f, 
		1.0f, -1.0f,  1.0f,		0.0f, 0.0f, 1.0f,	 1.0f,  0.0f,  0.0f,	0.0f, 0.0f,		0.0f, 0.0f, -1.0f, 
		1.0f, -1.0f, -1.0f,		0.0f, 0.0f, 1.0f,	 1.0f,  0.0f,  0.0f,	1.0f, 0.0f,		0.0f, 0.0f, -1.0f, 
							
		// back				 
		// position				// color			 // normals				// texcoords	// tangent 
		1.0f,  1.0f, -1.0f,		1.0f, 1.0f, 0.0f,	 0.0f,  0.0f, -1.0f,	1.0f, 1.0f,		-1.0f, 0.0f, 0.0f, 
		-1.0f,  1.0f, -1.0f,	1.0f, 1.0f, 0.0f,	 0.0f,  0.0f, -1.0f,	0.0f, 1.0f,		-1.0f, 0.0f, 0.0f, 
		-1.0f, -1.0f, -1.0f,	1.0f, 1.0f, 0.0f,	 0.0f,  0.0f, -1.0f,	0.0f, 0.0f,		-1.0f, 0.0f, 0.0f, 
		1.0f, -1.0f, -1.0f,		1.0f, 1.0f, 0.0f,	 0.0f,  0.0f, -1.0f,	1.0f, 0.0f,		-1.0f, 0.0f, 0.0f, 
							
		// left				 
		// position				// color			 // normals				// texcoords	// tangent 
		-1.0f,  1.0f,  1.0f,	1.0f, 0.0f, 1.0f,	-1.0f,  0.0f,  0.0f,	1.0f, 1.0f,		0.0f, 0.0f, 1.0f, 
		-1.0f,  1.0f, -1.0f,	1.0f, 0.0f, 1.0f,	-1.0f,  0.0f,  0.0f,	0.0f, 1.0f,		0.0f, 0.0f, 1.0f, 
		-1.0f, -1.0f, -1.0f,	1.0f, 0.0f, 1.0f,	-1.0f,  0.0f,  0.0f,	0.0f, 0.0f,		0.0f, 0.0f, 1.0f, 
		-1.0f, -1.0f,  1.0f,	1.0f, 0.0f, 1.0f,	-1.0f,  0.0f,  0.0f,	1.0f, 0.0f,		0.0f, 0.0f, 1.0f, 
							
		// top				 
		// position				// color			 // normals				// texcoords	// tangent 
		1.0f,  1.0f, -1.0f,		0.0f, 1.0f, 0.0f,	 0.0f,  1.0f,  0.0f,	1.0f, 1.0f,		1.0f, 0.0f, 0.0f, 
		-1.0f,  1.0f, -1.0f,	0.0f, 1.0f, 0.0f,	 0.0f,  1.0f,  0.0f,	0.0f, 1.0f,		1.0f, 0.0f, 0.0f, 
		-1.0f,  1.0f,  1.0f,	0.0f, 1.0f, 0.0f,	 0.0f,  1.0f,  0.0f,	0.0f, 0.0f,		1.0f, 0.0f, 0.0f, 
		1.0f,  1.0f,  1.0f,		0.0f, 1.0f, 0.0f,	 0.0f,  1.0f,  0.0f,	1.0f, 0.0f,		1.0f, 0.0f, 0.0f, 
							
		// bottom			 
		// position				// color			 // normals				// texcoords	// tangent 
		1.0f, -1.0f,  1.0f,		1.0f, 0.5f, 0.0f,	 0.0f, -1.0f,  0.0f,	1.0f, 1.0f,		1.0f, 0.0f, 0.0f, 
		-1.0f, -1.0f,  1.0f,	1.0f, 0.5f, 0.0f,	 0.0f, -1.0f,  0.0f,	0.0f, 1.0f,		1.0f, 0.0f, 0.0f, 
		-1.0f, -1.0f, -1.0f,	1.0f, 0.5f, 0.0f,	 0.0f, -1.0f,  0.0f,	0.0f, 0.0f,		1.0f, 0.0f, 0.0f, 
		1.0f, -1.0f, -1.0f,		1.0f, 0.5f, 0.0f,	 0.0f, -1.0f,  0.0f,	1.0f, 0.0f,		1.0f, 0.0f, 0.0f, 
	};

	GLsizei stride = 14 * sizeof(float); 

	// CUBE 
	glGenVertexArrays(1, &vao_cube); // vao-vertex array object 
	glBindVertexArray(vao_cube); 
	// create a common vbo for p, c, n, t 
	glGenBuffers(1, &vbo_cube); 
	glBindBuffer(GL_ARRAY_BUFFER, vbo_cube); 
	glBufferData(GL_ARRAY_BUFFER, sizeof(cube_PCNT), cube_PCNT, GL_STATIC_DRAW); 
	// for position 
	glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, stride, (void*)(0 * sizeof(float))); 
	glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION); 
	// for color 
	glVertexAttribPointer(AMC_ATTRIBUTE_COLOR, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float))); 
	glEnableVertexAttribArray(AMC_ATTRIBUTE_COLOR); 
	// for normals 
	glVertexAttribPointer(AMC_ATTRIBUTE_NORMAL, 3, GL_FLOAT, GL_FALSE, stride, (void*)(6 * sizeof(float))); 
	glEnableVertexAttribArray(AMC_ATTRIBUTE_NORMAL); 
	// for texCoords 
	glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GL_FLOAT, GL_FALSE, stride, (void*)(9*sizeof(float))); 
	glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD); 
	// for tangents 
	glVertexAttribPointer(AMC_ATTRIBUTE_TANGENT, 3, GL_FLOAT, GL_FALSE, stride, (void*)(11*sizeof(float))); 
	glEnableVertexAttribArray(AMC_ATTRIBUTE_TANGENT); 
	glBindVertexArray(0); 
} 

void initShaderProgram(void) 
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
	"in vec3 aNormal;\n" \
	"in vec3 aTangent;\n" \
	"in vec2 aTexCoord;\n" \

	"uniform mat4 uModelMatrix;\n" \
	"uniform mat4 uModelViewMatrix;\n" \
	"uniform mat4 uProjectionMatrix;\n" \

	"uniform vec4 uLightPosition;\n" \
	"uniform vec4 uViewPosition;\n" \

	"uniform int uIsNormalMappingEnabled;\n" \
	"uniform int uIsParallaxMappingEnabled;\n" \

	"out VS_OUT\n" \
	"{\n" \
	"	vec2 texCoord;\n" \
	"	vec3 viewDirection;\n" \
	"	vec3 lightDirection;\n" \
	"	vec3 worldSpaceNormal;\n" \
	"} vs_out;\n" \

	"void main(void)\n" \
	"{\n" \
	// calculate vertex position in view space 
	"vec3 fragPosition = (uModelMatrix * aPosition).xyz;\n" \

	"vs_out.viewDirection = (uViewPosition.xyz - fragPosition);" \
	"vs_out.lightDirection = uLightPosition.xyz - fragPosition;" \

	// if normal mapping then calculate viewDirection and lightDirection using TBN 
	"if(uIsNormalMappingEnabled == 1)\n" \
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
		"vec3 V = vs_out.viewDirection;\n" \
		"vs_out.viewDirection = normalize(vec3(dot(V, T), dot(V, B), dot(V, N)));\n" \
	"}\n" \

	// calculate normal in view space 
	"vs_out.worldSpaceNormal = mat3(uModelViewMatrix) * aNormal;" \

	"vs_out.texCoord = aTexCoord;\n" \

	// calculate clip-space position of each vertex
	"gl_Position = uProjectionMatrix * uModelViewMatrix * aPosition;" \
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
	"	vec2 texCoord;\n" \
	"	vec3 viewDirection;\n" \
	"	vec3 lightDirection;\n" \
	"	vec3 worldSpaceNormal;\n" \
	"} fs_in;\n" \

	"uniform vec4 uLightPosition;" \
	"uniform vec3 uLightAmbient;" \
	"uniform vec3 uLightDiffuse;" \
	"uniform vec3 uLightSpecular;" \
	"uniform float uMaterialShininess;" \

	"uniform vec3 uMaterialAmbient;" \
	"uniform vec3 uMaterialDiffuse;" \
	"uniform vec3 uMaterialSpecular;" \

	"uniform sampler2D uColorTextureSampler;\n" \
	"uniform sampler2D uNormalMapSampler;\n" \
	"uniform sampler2D uDepthMapSampler;\n" \

	"uniform int uIsNormalMappingEnabled;\n" \
	"uniform int uIsParallaxMappingEnabled;\n" \

	"uniform float uHeightScale;\n" \
	// "uniform float uPrecisionLevel;\n" \

	"out vec4 FragColor;\n" \

	"vec2 ParallaxMapping(vec2 texCoords, vec3 viewDirection)\n" \
	"{\n" \
	//	number of depth layers 
	"	const float minLayers = 8;\n" \
	"	const float maxLayers = 32;\n" 
	// "	float maxLayers = (uPrecisionLevel*10) * minLayers;\n" 
	"	float numLayers = mix(maxLayers, minLayers, abs(dot(vec3(0.0, 0.0, 1.0), viewDirection)));\n" \

	//	calculate size of each layer 
	"	float layerDepth = 1.0 / numLayers;\n" \
	//	depth of current layer 
	"	float currentLayerDepth = 0.0;\n" \
	//	amount to shift the texture coordinates per layer 
	"	vec2 P = viewDirection.xy * uHeightScale;\n" \
	"	vec2 deltaTexCoords = P / numLayers;\n" \

	// 	get initial values 
	"	vec2 currentTexCoords		= texCoords;\n" \
	"	float currentDepthMapValue 	= texture(uDepthMapSampler, currentTexCoords).r;\n" \
	"	while(currentLayerDepth < currentDepthMapValue)\n" \
	"	{\n" \
	"		currentTexCoords -= deltaTexCoords;\n" \
	"		currentDepthMapValue = texture(uDepthMapSampler, currentTexCoords).r;\n" \
	"		currentLayerDepth += layerDepth;\n" \
	"	}\n" \

	"	vec2 prevTexCoords = currentTexCoords + deltaTexCoords;\n" \

	"	float afterDepth = currentDepthMapValue - currentLayerDepth;\n" \
	"	float beforeDepth = texture(uDepthMapSampler, prevTexCoords).r - currentLayerDepth + layerDepth;\n" \

	"	float weight = afterDepth / (afterDepth - beforeDepth);\n" \
	"	vec2 finalTexCoords = prevTexCoords * weight + currentTexCoords * (1.0 - weight);\n" \

	"	return (finalTexCoords);\n" \
	"}\n" \

	"void main(void)" \
	"{" \
	// normalize incoming L, V vectors
	"vec3 normalizedViewDirection = normalize(fs_in.viewDirection);" \
	"vec3 normalizedLightDirection = normalize(fs_in.lightDirection);" \

	// if normal mapping enabled calculate texcoords using depth map else use texcoords passed as attribute 
	"vec2 texCoord;\n" \
	"if(uIsParallaxMappingEnabled == 1)\n" \
	"{\n" \
	"	texCoord = ParallaxMapping(fs_in.texCoord, normalizedViewDirection);\n" \
	"	if(texCoord.x > 1.0 || texCoord.y > 1.0 || texCoord.x < 0.0 || texCoord.y < 0.0)\n" \
	"		discard;\n" \
	"}\n" \
	"else\n" \
	"	texCoord = fs_in.texCoord;\n" \

	// if normal mapping enabled calculate normal using bump map else use normal passed as attribute 
	"vec3 normal;\n" \
	"if(uIsNormalMappingEnabled == 1)\n" \
	"	normal = normalize(texture(uNormalMapSampler, texCoord).rgb * 2.0 - vec3(1.0));\n" \
	"else\n" \
	"	normal = fs_in.worldSpaceNormal;\n" \

	// calulate R (for specular) 
	"vec3 reflectionVector = reflect(-normalizedLightDirection, normal);" \

	// calculate the diffuse and specular contributions for each FRAGMENT 
	"vec3 texture_color = texture(uColorTextureSampler, texCoord).rgb;" \

	"vec3 ambient = texture_color * uLightAmbient * uMaterialAmbient;" \
	"vec3 diffuse = max(dot(normal, normalizedLightDirection), 0.0) * texture_color;" \
	"vec3 specular_albedo = uLightSpecular * uMaterialSpecular;" \
	"vec3 specular = pow(max(dot(reflectionVector, normalizedViewDirection), 0.0), uMaterialShininess) * specular_albedo;" \

	// send the color output to fragment shader 
	"vec3 color = ambient + diffuse + specular;\n" \

	// write incoming color to framebuffer 
	"FragColor = vec4(color, 1.0f);" \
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
	shaderProgramObject = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(shaderProgramObject, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_POSITION, "aPosition"); 
	glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_NORMAL, "aNormal"); 
	glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord"); 
	glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_TANGENT, "aTangent"); 

	glAttachShader(shaderProgramObject, fragmentShaderObject); 

	// 3) tell to link shader objects to shader program objects 
	glLinkProgram(shaderProgramObject); 

	// 4) check for link error log 
	status = 0; 
	infoLogLength = 0; 
	szInfoLog = 0; 
	glGetProgramiv(shaderProgramObject, GL_LINK_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetProgramiv(shaderProgramObject, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetProgramInfoLog(shaderProgramObject, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "shader program object = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 

	// ----- SENDING DATA INTO UNIFORM ---------- 
	// matrices 
	modelMatrixUniform = glGetUniformLocation(shaderProgramObject, "uModelMatrix"); 
	modelViewMatrixUniform = glGetUniformLocation(shaderProgramObject, "uModelViewMatrix"); 
	projectionMatrixUniform = glGetUniformLocation(shaderProgramObject, "uProjectionMatrix"); 
	// lights 
	lightPositionUniform = glGetUniformLocation(shaderProgramObject, "uLightPosition"); 
	viewPositionUniform = glGetUniformLocation(shaderProgramObject, "uViewPosition"); 
	laUniform = glGetUniformLocation(shaderProgramObject, "uLightAmbient"); 
	ldUniform = glGetUniformLocation(shaderProgramObject, "uLightDiffuse"); 
	lsUniform = glGetUniformLocation(shaderProgramObject, "uLightSpecular"); 
	materialShininessUniform = glGetUniformLocation(shaderProgramObject, "uMaterialShininess"); 
	kaUniform = glGetUniformLocation(shaderProgramObject, "uMaterialAmbient"); 
	kdUniform = glGetUniformLocation(shaderProgramObject, "uMaterialDiffuse"); 
	ksUniform = glGetUniformLocation(shaderProgramObject, "uMaterialSpecular"); 
	// textures 
	colorTextureSamplerUniform = glGetUniformLocation(shaderProgramObject, "uColorTextureSampler"); 
	normalMapTextureSamplerUniform = glGetUniformLocation(shaderProgramObject, "uNormalMapSampler"); 
	depthMapTextureSamplerUniform = glGetUniformLocation(shaderProgramObject, "uDepthMapSampler");  
	// toggling
	normalMappingEnableUniform = glGetUniformLocation(shaderProgramObject, "uIsNormalMappingEnabled"); 
	parallaxMappingEnableUniform = glGetUniformLocation(shaderProgramObject, "uIsParallaxMappingEnabled"); 
	// parallax 
	depthScaleUniform = glGetUniformLocation(shaderProgramObject, "uHeightScale"); 
	// precisionLevelUniform = glGetUniformLocation(shaderProgramObject, "uPrecisionLevel"); 
} 

void resize(int width, int height)
{
	// code
	// If height accidentally becomes 0 or less, then make it 1
	if(height <= 0)
	{
		height = 1;
	}

	// Set the View port
	glViewport(0, 0, (GLsizei)(width), (GLsizei)(height)); 

	perspectiveProjectionMatrix = vmath::perspective(
		45.0f, // fov 
		(GLfloat)width/(GLfloat)height, // aspect ratio 
		0.1f, // near 
		100.f // far  
	); 
}

void display(void)
{
	// code
	// Clear OpenGL buffers
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	if (ImGuiManager::IsEnabled())
	{
		// Start new ImGui frame
		ImGuiManager::NewFrame();
	}

	// use shader program object 
	glUseProgram(shaderProgramObject); 

	mat4 modelMatrix = mat4::identity(); 
	mat4 viewMatrix = lookat(vec3(camX, camY, camZ), vec3(0.0, 0.0, 0.0), vec3(0.0, 1.0, 0.0)); 
	mat4 translationMatrix = mat4::identity(); 

	translationMatrix = vmath::translate(0.0f, 0.0f, -4.0f); 
	
	mat4 rotationMatrix = mat4::identity(); 
	mat4 rotationMatrixX = mat4::identity(); 
	rotationMatrixX = vmath::rotate(angleCubeX, 1.0f, 0.0f, 0.0f);
	mat4 rotationMatrixY = mat4::identity(); 
	rotationMatrixY = vmath::rotate(angleCubeY, 0.0f, 1.0f, 0.0f);
	mat4 rotationMatrixZ = mat4::identity(); 
	rotationMatrixZ = vmath::rotate(angleCubeZ, 0.0f, 0.0f, 1.0f);
	rotationMatrix = rotationMatrixX * rotationMatrixY * rotationMatrixZ; 
	
	modelMatrix = translationMatrix * rotationMatrix; 
	mat4 modelViewMatrix = viewMatrix * modelMatrix; 
	glUniformMatrix4fv(modelMatrixUniform, 1, GL_FALSE, modelMatrix);
	glUniformMatrix4fv(modelViewMatrixUniform, 1, GL_FALSE, modelViewMatrix);
	glUniformMatrix4fv(projectionMatrixUniform, 1, GL_FALSE, perspectiveProjectionMatrix);  
	glUniform4fv(viewPositionUniform, 1, vec3(camX, camY, camZ));  
	glUniform4fv(lightPositionUniform, 1, lightPosition);  
	glUniform3fv(laUniform, 1, lightAmbient);  
	glUniform3fv(ldUniform, 1, lightDiffuse);  
	glUniform3fv(lsUniform, 1, lightSpecular);  
	glUniform1f(materialShininessUniform, materialShininess); 
	glUniform3fv(kaUniform, 1, materialAmbient);  
	glUniform3fv(kdUniform, 1, materialDiffuse);  
	glUniform3fv(ksUniform, 1, materialSpecular);  

	glActiveTexture(GL_TEXTURE0); 
	glBindTexture(GL_TEXTURE_2D, colorTexture.id); 
	glUniform1i(colorTextureSamplerUniform, 0); 
	
	if(bNormalMapping == true) 
	{
		glUniform1i(normalMappingEnableUniform, 1);  
		glActiveTexture(GL_TEXTURE1); 
		glBindTexture(GL_TEXTURE_2D, normalMapTexture.id); 
		glUniform1i(normalMapTextureSamplerUniform, 1); 
	} 
	else
	{ 
		glUniform1i(normalMappingEnableUniform, 0);  
	} 

	if(bParallaxMapping == true) 
	{
		glUniform1i(parallaxMappingEnableUniform, 1);  
		glUniform1f(depthScaleUniform, textureDepth_ParallaxMapping);
		// glUniform1i(precisionLevelUniform, precisionLevel_ParallaxMapping);
		
		glActiveTexture(GL_TEXTURE2); 
		glBindTexture(GL_TEXTURE_2D, depthTexture.id); 
		glUniform1i(depthMapTextureSamplerUniform, 2);
	} 
	else
	{ 
		glUniform1i(parallaxMappingEnableUniform, 0);  
	} 
	
	// cube 
	glBindVertexArray(vao_cube); 
	glDrawArrays(GL_TRIANGLE_FAN, 0, 4); 
	glDrawArrays(GL_TRIANGLE_FAN, 4, 4); 
	glDrawArrays(GL_TRIANGLE_FAN, 8, 4); 
	glDrawArrays(GL_TRIANGLE_FAN, 12, 4); 
	glDrawArrays(GL_TRIANGLE_FAN, 16, 4); 
	glDrawArrays(GL_TRIANGLE_FAN, 20, 4); 
	glBindVertexArray(0); 

	// unuse shader program object  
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

void update(void)
{
	// code 
	// angleCubeX = angleCubeX + 0.02f; 
	// if(angleCubeX > 360.0f) 
	// 	angleCubeX -= 360.0f; 
	// angleCubeY = angleCubeY + 0.02f; 
	// if(angleCubeY > 360.0f) 
	// 	angleCubeY -= 360.0f; 
	// angleCubeZ = angleCubeZ + 0.02f; 
	// if(angleCubeZ > 360.0f) 
	// 	angleCubeZ -= 360.0f; 
}

void uninitialize(void)
{
	
	// function declarations
	void toggleFullScreen(void);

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

	// delete textures 
	if(depthTexture.id != 0)
	{
		glDeleteTextures(1, &depthTexture.id); 
		memset((void*)&depthTexture, 0, sizeof(Texture)); 
	} 
	if(normalMapTexture.id != 0)
	{
		glDeleteTextures(1, &normalMapTexture.id); 
		memset((void*)&normalMapTexture, 0, sizeof(Texture)); 
	} 
	if(colorTexture.id != 0)
	{
		glDeleteTextures(1, &colorTexture.id); 
		memset((void*)&colorTexture, 0, sizeof(Texture)); 
	} 

	if(vbo_cube) 
	{
		glDeleteBuffers(1, &vbo_cube); 
		vbo_cube = 0; 
	}
	// free vao 
	if(vao_cube) 
	{
		glDeleteVertexArrays(1, &vao_cube); 
		vao_cube = 0; 
	}

	// Detach, delete shader objects and delete shaderProgramObject 
	if(shaderProgramObject) 
	{
		glUseProgram(shaderProgramObject); 
		
		GLint numShaders; 
		glGetProgramiv(shaderProgramObject, GL_ATTACHED_SHADERS, &numShaders); 
		if(numShaders > 0) 
		{
			GLuint* pShaders = (GLuint*)malloc(numShaders * sizeof(GLuint)); 
			if(pShaders != NULL) 
			{
				glGetAttachedShaders(shaderProgramObject, numShaders, NULL, pShaders);
				
				for(GLint i = 0; i < numShaders; ++i) 
				{
					glDetachShader(shaderProgramObject, pShaders[i]); 
					glDeleteShader(pShaders[i]); 
					pShaders[i] = 0; 
				}

				free(pShaders); 
				pShaders = 0; 
			}
		}

		glUseProgram(0); 
		glDeleteProgram(shaderProgramObject);   
	}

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
