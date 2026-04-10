// TODO: use geometry shader to generate texCoords in texture shader 

// Win32 headers
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

#include <vector> 

// Custom heander files
#include "OGL.h"

// OpenGL header files
#include <gl/glew.h> 	
#include <gl/GL.h> 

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

#define FBO_WIDTH  512 
#define FBO_HEIGHT 512 

#define NR_FLARES	8

int winWidth=0, winHeight=0; // this variable store window dimention at any given instance  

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

// shader programs + their uniforms 
GLuint textureProgramObject = 0; 
GLuint mvpMatrixUniform_bwProgram = 0; 
GLuint textureSamplerUniform_bwProgram = 0; 

GLuint flareProgramObject; 
GLuint textureSamplerUniform_flareProgram = 0; 
GLuint flareSizeUniform_flareProgram = 0; 
GLuint brightnessUniform_flareProgram = 0; 

enum 
{
	AMC_ATTRIBUTE_POSITION = 0, 
	AMC_ATTRIBUTE_COLOR, 
	AMC_ATTRIBUTE_TEXCOORD, // (1) 
}; 

// object related variables 
GLuint vao_rectangle = 0;
GLuint vbo_position_rectangle = 0; 
GLuint vbo_color_rectangle = 0;
GLuint vbo_texCoord_rectangle = 0;

// matrices 
mat4 modelMatrix; 
mat4 viewMatrix; 
mat4 modelViewMatrix; 
mat4 perspectiveProjectionMatrix; 
mat4 translationMatrix; 
mat4 scaleMatrix; 
mat4 modelViewProjectionMatrix; 
mat4 perspectiveProjectionMatrix_fbo; 

// fbo related 
GLuint fbo = 0; 
GLuint rbo = 0; // rbo -> render buffer object 
GLuint fbo_texture = 0; 

// variables related to File I/O
char gszLogFileName[] = "Log.txt";
FILE *gpFile = NULL;

// Active Window related variables
BOOL gbActiveWindow = FALSE;

// Exit keypress related
BOOL gbEscapeKeyIsPressed = FALSE;

// variables for textures 
typedef struct Texture
{
    unsigned int id;
    int width;
    int height;
    int components;
} Texture;

Texture texture_sun; 
GLuint textureSamplerUniform = 0; 

// light related variables 
GLfloat lightPosition[4] = {-3.0, 2.0, -8.0, 1.0}; 

// flare lens related variables 
vec2 lightPositionOnScreen; 
vec2 CENTER_SCREEN = vec2(0.5); 
GLuint* flareTextures; 
vec2* flarePositions; 
float* flareScales; 
float spacing = 0.25; 

GLuint vao_flare; 
GLuint vbo_flare; 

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

		case 'a':
		case 'A':
			lightPosition[0] -= 0.1f; 
			break; 
		case 'd':
		case 'D':
			lightPosition[0] += 0.1f; 
			break; 
		case 'w':
		case 'W':
			lightPosition[1] += 0.1f; 
			break; 
		case 's':
		case 'S':
			lightPosition[1] -= 0.1f; 
			break; 

		case 'p': 
		case 'P': 
			fprintf(gpFile, "lightPos real=(%.2f,%.2f) onScreen=(%.2f,%.2f)\n", 
				lightPosition[0], lightPosition[1], lightPositionOnScreen[0], lightPositionOnScreen[1]
			); 
			fflush(gpFile); 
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

		ShowCursor(FALSE); // Optional step : If upon Full Screen, should the cursor be displayed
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
	int initFullscreenTextureProgram(void); 
	int initTextureProgram(void); 	
	int initFlareProgram(void); 
	int initRectangle(void); 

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

	// shader programs 
	assert(initTextureProgram() == 0); 
	assert(initFlareProgram() == 0); 
	
	// objects 
	initRectangle(); 

	// ------------- lens flare related initialization --------- 
	flareTextures = (GLuint*)malloc(NR_FLARES * sizeof(GLuint)); 
	flarePositions = (vec2*)malloc(NR_FLARES * sizeof(vec2)); 
	flareScales = (float*)malloc(NR_FLARES * sizeof(flareScales)); 

	const char* flareTextureImages[] = 
	{
		"textures/tex1.png", 
		"textures/tex2.png", 
		"textures/tex3.png", 
		"textures/tex4.png", 
		"textures/tex5.png", 
		"textures/tex6.png", 
		"textures/tex7.png", 
		"textures/tex8.png"
	}; 

	for(int i = 0; i < 8; ++i) 
	{
		Texture texture = loadTexture(flareTextureImages[i], FALSE); 
		flareTextures[i] = texture.id;  
	}

	flareScales[0] = 0.2f;
	flareScales[1] = 0.23f;
	flareScales[2] = 0.1f;
	flareScales[3] = 0.05f;
	flareScales[4] = 0.07f;
	flareScales[5] = 0.3f;
	flareScales[6] = 0.4f;
	flareScales[7] = 0.6f;

	// depth related code 
	glClearDepth(1.0f); 
	glEnable(GL_DEPTH_TEST); 
	glDepthFunc(GL_LEQUAL); 

	// Instruct OpenGl to choose the colour to clear the screen 
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

	// load textures 
	glEnable(GL_BLEND); 
	glBlendFunc(GL_SRC_ALPHA, GL_ONE); 

	texture_sun = loadTexture("textures/sun.png", FALSE); 

	perspectiveProjectionMatrix = mat4::identity(); 

	// Warmup resize
	resize(WIN_WIDTH, WIN_HEIGHT);
		
	return (0);
}

int initTextureProgram(void) 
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
	
	"out vec2 out_TexCoord;\n" \
	
	"uniform mat4 uMVPMatrix;\n" \
	
	"void main(void) \n" \
	"{\n" \
	"	gl_Position = uMVPMatrix * aPosition;\n" \
	"	out_TexCoord = aTexCoord;\n" \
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
	"out vec4 FragColor;"
	
	"void main(void)\n" \
	"{\n" \
	"	FragColor = texture(uTextureSampler, out_TexCoord);\n" \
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
	textureProgramObject = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(textureProgramObject, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(textureProgramObject, AMC_ATTRIBUTE_POSITION, "aPosition"); // address fixation 
	glBindAttribLocation(textureProgramObject, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord"); // address fixation 

	glAttachShader(textureProgramObject, fragmentShaderObject); 

	// 3) tell to link shader objects to shader program objects 
	glLinkProgram(textureProgramObject); 

	// 4) check for link error log 
	status = 0; 
	infoLogLength = 0; 
	szInfoLog = 0; 
	glGetProgramiv(textureProgramObject, GL_LINK_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetProgramiv(textureProgramObject, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetProgramInfoLog(textureProgramObject, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "shader program object = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 

	// ----- SENDING DATA INTO UNIFORM ---------- 
	mvpMatrixUniform_bwProgram = glGetUniformLocation(textureProgramObject, "uMVPMatrix"); 
	textureSamplerUniform_bwProgram = glGetUniformLocation(textureProgramObject, "uTextureSampler"); 
	
	return (0); 
}

int initFlareProgram(void) 
{
	// function declarations 
	void uninitialize(void); 

	// code 
	// ================= vertex shader ======================= 
	// 1) Write the shader source code 
	const GLchar* vertexShaderSourceCode = 
	"#version 460 core\n" \
	"in vec2 aPosition;\n" \
	"uniform float uFlareSize;\n" \
	"void main(void) \n" \
	"{\n" \
	"gl_Position =  vec4(aPosition, 0.0, 1.0);\n" \
	"gl_PointSize = uFlareSize * 400;\n" \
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
	"uniform sampler2D uTextureSampler;\n" \
	"uniform float uBrightness;\n" \
	"out vec4 FragColor;"
	"void main(void)\n" \
	"{\n" \
	"FragColor = texture(uTextureSampler, gl_PointCoord)*(uBrightness*3.0);\n" \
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
	flareProgramObject = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(flareProgramObject, vertexShaderObject); 
	glBindAttribLocation(flareProgramObject, AMC_ATTRIBUTE_POSITION, "aPosition"); 
	glAttachShader(flareProgramObject, fragmentShaderObject); 

	// 3) tell to link shader objects to shader program objects 
	glLinkProgram(flareProgramObject); 

	// 4) check for link error log 
	status = 0; 
	infoLogLength = 0; 
	szInfoLog = 0; 
	glGetProgramiv(flareProgramObject, GL_LINK_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetProgramiv(flareProgramObject, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetProgramInfoLog(flareProgramObject, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "shader program object = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 

	// ----- SENDING DATA INTO UNIFORM ---------- 
	textureSamplerUniform_flareProgram = glGetUniformLocation(flareProgramObject, "uTextureSampler"); 
	flareSizeUniform_flareProgram = glGetUniformLocation(flareProgramObject, "uFlareSize"); 
	brightnessUniform_flareProgram = glGetUniformLocation(flareProgramObject, "uBrightness"); 

	glGenVertexArrays(1, &vao_flare); // vao-vertex array object 
	glBindVertexArray(vao_flare); 
	
	// position  
	glGenBuffers(1, &vbo_flare); 
	glBindBuffer(GL_ARRAY_BUFFER, vbo_flare); 
	glBufferData(GL_ARRAY_BUFFER, sizeof(vec2)*NR_FLARES, NULL, GL_DYNAMIC_DRAW); 
	glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 2, GL_FLOAT, GL_FALSE, 0, NULL); 
	glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION); 
	glBindBuffer(GL_ARRAY_BUFFER, 0); 

	glBindVertexArray(0); 

	glEnable(GL_POINT_SPRITE); 
	glEnable(GL_TEXTURE_2D); 
	glEnable(GL_PROGRAM_POINT_SIZE); 
	glEnable(GL_BLEND); 
	glBlendFunc(GL_ONE, GL_ONE); 

	return (0); 
}

int initRectangle(void) 
{
	// code 
	// provide vertex position, color, normal, texCoord, etc... 
	const GLfloat rectangle_position[] = 
	{
		1.0f, 1.0f, 0.0f,	1.0f, 1.0f, 
		-1.0f, 1.0f, 0.0f,	0.0f, 1.0f, 
		-1.0f, -1.0f, 0.0f,	0.0f, 0.0f, 
		1.0f, -1.0f, 0.0f,	1.0f, 0.0f
	}; 

	// RECTANGLE 
	glGenVertexArrays(1, &vao_rectangle); // vao-vertex array object 
	glBindVertexArray(vao_rectangle); 
	
	// position  
	glGenBuffers(1, &vbo_position_rectangle); 
	glBindBuffer(GL_ARRAY_BUFFER, vbo_position_rectangle); 
	glBufferData(GL_ARRAY_BUFFER, sizeof(rectangle_position), rectangle_position, GL_STATIC_DRAW); 

	glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 5*sizeof(float), (void*)(0*sizeof(float))); 
	glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION); 
	
	glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GL_FLOAT, GL_FALSE, 5*sizeof(float), (void*)(3*sizeof(float))); 
	glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD); 
	
	glBindBuffer(GL_ARRAY_BUFFER, 0); 

	glBindVertexArray(0); 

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

float GetLength(vec2 vector) {
    return sqrt((vector[0] * vector[0]) + (vector[1] * vector[1]));
}

void display(void)
{
	// function declarations 
	vec2 convertToScreenSpace(vec3 worldPos, mat4 viewMatrix, mat4 projectionMatrix); 
	void calculateFlarePositions(vec2 sunToCenterVector, vec2 lightScreenPosition); 

	// code
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	modelMatrix = mat4::identity(); 
	viewMatrix = mat4::identity(); 
	modelViewMatrix = mat4::identity(); 
	translationMatrix = mat4::identity(); 

	// ==========  SCENE AND SUN ================ 
	glUseProgram(textureProgramObject); 
	{
		translationMatrix = vmath::translate(lightPosition[0], lightPosition[1], lightPosition[2]); 
		scaleMatrix = vmath::scale(vec3(0.8)); 
		modelMatrix = translationMatrix * scaleMatrix; 
		modelViewMatrix = viewMatrix * modelMatrix; 
		
		modelViewProjectionMatrix = mat4::identity(); 
		modelViewProjectionMatrix = perspectiveProjectionMatrix * modelViewMatrix;  
		
		glUniformMatrix4fv(mvpMatrixUniform_bwProgram, 1, GL_FALSE, modelViewProjectionMatrix);  

		glActiveTexture(GL_TEXTURE0); 
		glBindTexture(GL_TEXTURE_2D, texture_sun.id); 
		glUniform1i(textureSamplerUniform, 0); 

		glEnable(GL_BLEND); 
		glBlendFunc(GL_SRC_ALPHA, GL_ONE); 

		glBindVertexArray(vao_rectangle); 
		glDrawArrays(GL_TRIANGLE_FAN, 0, 4); 
		glBindVertexArray(0); 

		glDisable(GL_BLEND); 
	}
	glUseProgram(0); 

	// =============== LENS FLARE ================ 

	// 1) convert sun pos to screen coords 
	lightPositionOnScreen = convertToScreenSpace(
									vec3(lightPosition[0], lightPosition[1], lightPosition[2]), 
									viewMatrix, 
									perspectiveProjectionMatrix
								); 
	
	// render flare only if light position is inside the screen 
	if(! (lightPositionOnScreen[0] <= 0.0  || lightPositionOnScreen[0] >= 1.0 || lightPositionOnScreen[1] <= 0.0 || lightPositionOnScreen[1] >= 1.0))
	{	
		// 2) calculate line from sun through center screen 
		vec2 sunToCenter = CENTER_SCREEN - lightPositionOnScreen; 

		// 3) calculate brightness from distance 
		float brightness = 1 - (GetLength(sunToCenter) / 0.6f); 

		// 4) calculare flare positions 
		if(brightness > 0.0)
		{ 
			calculateFlarePositions(sunToCenter, lightPositionOnScreen); 

			// 5) render flares 
			for(int i = 0; i < NR_FLARES; ++i) 
			{
				glUseProgram(flareProgramObject); 

				glBindVertexArray(vao_flare); 

				for(int i = 0; i < NR_FLARES; ++i) 
					fprintf(gpFile, "%.2f, %.2f\n", flarePositions[i][0], flarePositions[i][1]); 

				glUniform1f(flareSizeUniform_flareProgram, flareScales[i]); 
				glUniform1f(brightnessUniform_flareProgram, brightness); 

				flarePositions[i][0] = (flarePositions[i][0] * 2.0f) - 1.0f; 
				flarePositions[i][1] = 1.0f - (flarePositions[i][1] * 2.0f); 
				glBindBuffer(GL_ARRAY_BUFFER, vbo_flare); 
				glBufferData(GL_ARRAY_BUFFER, sizeof(vec2), flarePositions[i], GL_DYNAMIC_DRAW); 
				glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 2, GL_FLOAT, GL_FALSE, 0, NULL); 
				glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION); 
				glBindBuffer(GL_ARRAY_BUFFER, 0); 

				glActiveTexture(GL_TEXTURE0); 
				glBindTexture(GL_TEXTURE_2D, flareTextures[i]); 
				glUniform1i(textureSamplerUniform, 0); 

				glEnable(GL_BLEND); 
				glBlendFunc(GL_SRC_ALPHA, GL_ONE); 

				glDrawArrays(GL_POINTS, 0, 1); 
				glBindVertexArray(0); 

				glDisable(GL_BLEND); 
				
				glUseProgram(0); 
			}
		} 
	} 

	// Swap the buffers
	SwapBuffers(ghdc);
}

vmath::mat4 transpose(const vmath::mat4 &m) 
{ 
	vmath::mat4 t; 
	
	for (int i = 0; i < 4; ++i) 
	{ 
		for (int j = 0; j < 4; ++j) 
		{ 
			t[i][j] = m[j][i]; 
		} 
	} 
	return t; 
}

vec2 convertToScreenSpace(vec3 worldPos, mat4 viewMatrix, mat4 projectionMatrix) 
{
	// variable declarations 
	vec2 screenPos; 

	// Step 1: world -> view 
	vec4 viewPos = vec4(worldPos, 1.0) * transpose(viewMatrix); 
	// Step 2: view -> clip 
	vec4 clipPos = viewPos * transpose(projectionMatrix); 

	if(clipPos[3] <= 0.0f) 
		return (vec2(10.0, 10.0)); // position out of screen 
	
	// Step 3: perspective divide 
	clipPos[0] /= clipPos[3]; 
	clipPos[1] /= clipPos[3]; 
	clipPos[2] /= clipPos[3]; 

	// Step 4: NDC [-1,1] -> screen [0,1] 
	screenPos[0] = (clipPos[0] + 1.0f) * 0.5f; 
	screenPos[1] = 1.0f - (clipPos[1] + 1.0f) * 0.5f; // flip Y so top-left is (0,0)	

	return (screenPos); 
}

void calculateFlarePositions(vec2 sunToCenterVector, vec2 lightScreenPosition)
{
	for(int i = 0; i < NR_FLARES; ++i) 
	{
		vec2 direction = vec2(sunToCenterVector); 
		direction = direction * (i * spacing); 
		vec2 flarePosition = lightPositionOnScreen + direction; 
		flarePositions[i] = flarePosition; 
	} 
} 

void update(void)
{
	// code
}

void uninitialize(void)
{
	for(int i = 0; i < NR_FLARES; ++i) 
		fprintf(gpFile, "flareposition[%d]=%.2f, %.2f\n", i, flarePositions[i][0], flarePositions[i][1]); 
}

int uninitializeRectangle(void) 
{
	// free vbo 
	if(vbo_texCoord_rectangle) 
	{
		glDeleteBuffers(1, &vbo_texCoord_rectangle); 
		vbo_texCoord_rectangle = 0; 
	}
	if(vbo_position_rectangle) 
	{
		glDeleteBuffers(1, &vbo_position_rectangle); 
		vbo_position_rectangle = 0; 
	}

	// free vao 
	if(vao_rectangle) 
	{
		glDeleteVertexArrays(1, &vao_rectangle); 
		vao_rectangle = 0; 
	}

	return (0); 
}

int uninitializeShaderProgram(GLuint* pShaderProgram) 
{
	// variable declarations 
	GLuint shaderProgramObject = 0; 

	// code 
	shaderProgramObject = *pShaderProgram; 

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

		*pShaderProgram = 0; 
	}

	return (0); 
} 
