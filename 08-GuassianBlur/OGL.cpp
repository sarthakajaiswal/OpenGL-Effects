// Win32 headers
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

// Custom heander files
#include "OGL.h"

// OpenGL header files
#include <gl/glew.h> 	// this header file must be included before gl/GL.h 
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

#define BLUR_FBO_WIDTH  128 
#define BLUR_FBO_HEIGHT 128 

// this variables store height of window at any given time 
int winWidth = 0, winHeight = 0; 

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

enum 
{
	AMC_ATTRIBUTE_POSITION = 0, 
	AMC_ATTRIBUTE_TEXCOORD,  
}; 

// shader related variables 
GLuint shaderProgramObject_texturedQuad=0; 
GLuint textureSamplerUniform_texturedQuad=0; 

// horizontal blur related 
GLuint shaderProgramObject_hBlur = 0; 
GLuint targetWidthUniform_hBlur = 0; 
GLuint textureSamplerUniform_hBlur = 0; 

// vertical blur related 
GLuint shaderProgramObject_vBlur = 0; 
GLuint targetHeightUniform_vBlur = 0; 
GLuint textureSamplerUniform_vBlur = 0; 

// fbo related variables 
// scene textured passed to hblurProgram creates texture in fbo_texture_hBlur 
GLuint fbo_hBlur = 0; 
GLuint rbo_hBlur = 0; 
GLuint fbo_texture_hBlur = 0; 

// texture in fbo_texture_hBlur in then passed to fbo_vBlur which creates our final fbo_texture_vBlur  
GLuint fbo_vBlur = 0; 
GLuint rbo_vBlur = 0; 
GLuint fbo_texture_vBlur = 0; 

// object related variables : textured quad 
GLuint vao_texturedQuad = 0;
GLuint vbo_position_texturedQuad = 0; 
GLuint vbo_texCoord_texturedQuad = 0;

// uniforms 
GLuint mvpMatrixUniform = 0; 

// matrices 
mat4 perspectiveProjectionMatrix; 

// variables related to File I/O
char gszLogFileName[] = "Log.txt";
FILE *gpFile = NULL;

// Active Window related variables
BOOL gbActiveWindow = FALSE;

// Exit keypress related
BOOL gbEscapeKeyIsPressed = FALSE;

// variables for textures 
// structure definitions 
struct Texture 
{
    unsigned int id; 
    int width; 
    int height; 
    int components; 
}; 

// typedefs 
typedef struct Texture Texture; 

Texture texture_scene; 

// toggling related variables 
int bBlur = 0; 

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

		case '0':
			bBlur = 0; 
			break;

		case '1':
			bBlur = 1; 
			break;

		case '2':
			bBlur = 2; 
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
	void printGLInfo(void); 
	void uninitialize(void); 
	void initTexturedQuadProgram(void); 
	void initTexturedQuad(void); 
	void initHorizontalBlurProgram(void); 
	void initVerticalBlurProgram(void); 
	BOOL createAndPrepareFBOForDrawing(GLuint textureWidth, GLuint textureHeight, GLuint* pfbo, GLuint* prbo, GLuint* pfboTexture); 
	Texture loadTexture(const char* pathToImage, BOOL bFlipImage); 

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

	printGLInfo(); 
	
	// shader program initializations 
	initTexturedQuadProgram(); 
	initTexturedQuad(); 

	initHorizontalBlurProgram(); 
	initVerticalBlurProgram(); 

	// fbo creation 
	createAndPrepareFBOForDrawing(BLUR_FBO_WIDTH, BLUR_FBO_HEIGHT, &fbo_hBlur, &rbo_hBlur, &fbo_texture_hBlur);  
	createAndPrepareFBOForDrawing(BLUR_FBO_WIDTH, BLUR_FBO_HEIGHT, &fbo_vBlur, &rbo_vBlur, &fbo_texture_vBlur);  

	// depth related code 
	glClearDepth(1.0f); 
	glEnable(GL_DEPTH_TEST); 
	glDepthFunc(GL_LEQUAL); 

	// Instruct OpenGl to choose the colour to clear the screen 
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

	// load textures 
	texture_scene = loadTexture("image.png", TRUE); 
	if(texture_scene.id == 0) 
	{
		fprintf(gpFile, "initialize(): loadTexture() failed to create image texture\n"); 
		return (-7); 
	}

	perspectiveProjectionMatrix = mat4::identity(); 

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

Texture loadTexture(const char* pathToImage, BOOL bFlipImage) 
{
	// function prototypes 
	void uninitialize(void); 

	// variable declarations 
	Texture texture; 
	unsigned char* pData = NULL; 

	// code 
	if(bFlipImage == TRUE) 
	{
		stbi_set_flip_vertically_on_load(1); 
	} 

	// get the image data 
	pData = stbi_load(pathToImage, &texture.width, &texture.height, &texture.components, 0); 
	if(pData == NULL) 
	{
		fprintf(gpFile, "Texture loading failed for %s\n", pathToImage); 
		uninitialize(); 
		exit(EXIT_FAILURE); 
	}  	
	
	// generate OpenGL texture object 
	glPixelStorei(GL_UNPACK_ALIGNMENT, 4); 	
	glGenTextures(1, &texture.id);
	glBindTexture(GL_TEXTURE_2D, texture.id); 

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);  
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); 
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

	GLenum format; 
	switch(texture.components) 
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
		texture.width, 
		texture.height, 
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

void initHorizontalBlurProgram(void) 
{
	// function declarations 
	void uninitialize(void); 

	// code 
	const GLchar* vertexShaderSourceCode = 
	"#version 460 core\n" \
	
	"in vec4 aPosition;\n" \
	"in vec2 aTexCoord;\n" \

	"uniform float uTargetWidth;\n" \
	
	"out vec2 out_blurTexCoords[11];\n" \
	
	"void main(void) \n" \
	"{\n" \
		"gl_Position = aPosition;\n" \

		"vec2 centerTexCoords = aPosition.xy * 0.5 + 0.5;\n" \

		"float pixelSize = 1.0 / 512.0;\n" \

		"for(int i = -5; i <= 5; ++i)\n" \
		"{\n" \
			"out_blurTexCoords[i+5] = centerTexCoords + vec2(pixelSize * i, 0.0);\n" \
		"}\n" \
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
	// (4) 
	"#version 460 core\n" \
	
	"in vec2 out_blurTexCoords[11];\n" \
	
	"uniform sampler2D uTextureSampler;\n" \
	
	"out vec4 FragColor;" \
	
	"void main(void)\n" \
	"{\n" \
	"	FragColor = vec4(0.0);\n" \
	"	FragColor += texture(uTextureSampler, out_blurTexCoords[0]) * 0.0093;\n" \
	"	FragColor += texture(uTextureSampler, out_blurTexCoords[1]) * 0.028002;\n" \
	"	FragColor += texture(uTextureSampler, out_blurTexCoords[2]) * 0.065984;\n" \
	"	FragColor += texture(uTextureSampler, out_blurTexCoords[3]) * 0.121703;\n" \
	"	FragColor += texture(uTextureSampler, out_blurTexCoords[4]) * 0.175713;\n" \
	"	FragColor += texture(uTextureSampler, out_blurTexCoords[5]) * 0.198596;\n" \
	"	FragColor += texture(uTextureSampler, out_blurTexCoords[4]) * 0.175713;\n" \
	"	FragColor += texture(uTextureSampler, out_blurTexCoords[3]) * 0.121703;\n" \
	"	FragColor += texture(uTextureSampler, out_blurTexCoords[2]) * 0.065984;\n" \
	"	FragColor += texture(uTextureSampler, out_blurTexCoords[1]) * 0.028002;\n" \
	"	FragColor += texture(uTextureSampler, out_blurTexCoords[0]) * 0.0093;\n" \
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
	shaderProgramObject_hBlur = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(shaderProgramObject_hBlur, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(shaderProgramObject_hBlur, AMC_ATTRIBUTE_POSITION, "aPosition"); // address fixation 
	glBindAttribLocation(shaderProgramObject_hBlur, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord"); 

	glAttachShader(shaderProgramObject_hBlur, fragmentShaderObject); 

	// 3) tell to link shader objects to shader program objects 
	glLinkProgram(shaderProgramObject_hBlur); 

	// 4) check for link error log 
	status = 0; 
	infoLogLength = 0; 
	szInfoLog = 0; 
	glGetProgramiv(shaderProgramObject_hBlur, GL_LINK_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetProgramiv(shaderProgramObject_hBlur, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetProgramInfoLog(shaderProgramObject_hBlur, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "shader program object = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 

	// ----- SENDING DATA INTO UNIFORM ---------- 
	targetWidthUniform_hBlur = glGetUniformLocation(shaderProgramObject_hBlur, "uTargetWidth"); 
	textureSamplerUniform_hBlur = glGetUniformLocation(shaderProgramObject_hBlur, "uTextureSampler"); 
} 

void initVerticalBlurProgram(void) 
{
	// function declarations 
	void uninitialize(void); 

	// code 
	const GLchar* vertexShaderSourceCode = 
	"#version 460 core\n" \
	
	"in vec4 aPosition;\n" \
	"in vec2 aTexCoord;\n" \

	"uniform float uTargetWidth;\n" \
	
	"out vec2 out_blurTexCoords[11];\n" \
	
	"void main(void) \n" \
	"{\n" \
	"	gl_Position = aPosition;\n" \

	"	vec2 centerTexCoords = aPosition.xy * 0.5 + 0.5;\n" \
	"	float pixelSize = 1.0 / 512.0;\n" \

	"	for(int i = -5; i <= 5; ++i)\n" \
	"	{\n" \
	"		out_blurTexCoords[i+5] = centerTexCoords + vec2(0.0, pixelSize * i);\n" \
	"	}\n" \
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
		"in vec2 out_blurTexCoords[11];\n" \
		"uniform sampler2D uTextureSampler;\n" \
		"out vec4 FragColor;" \
		"void main(void)\n" \
		"{\n" \
		"	FragColor = vec4(0.0);\n" \
		"	FragColor += texture(uTextureSampler, out_blurTexCoords[0]) * 0.0093;\n" \
		"	FragColor += texture(uTextureSampler, out_blurTexCoords[1]) * 0.028002;\n" \
		"	FragColor += texture(uTextureSampler, out_blurTexCoords[2]) * 0.065984;\n" \
		"	FragColor += texture(uTextureSampler, out_blurTexCoords[3]) * 0.121703;\n" \
		"	FragColor += texture(uTextureSampler, out_blurTexCoords[4]) * 0.175713;\n" \
		"	FragColor += texture(uTextureSampler, out_blurTexCoords[5]) * 0.198596;\n" \
		"	FragColor += texture(uTextureSampler, out_blurTexCoords[4]) * 0.175713;\n" \
		"	FragColor += texture(uTextureSampler, out_blurTexCoords[3]) * 0.121703;\n" \
		"	FragColor += texture(uTextureSampler, out_blurTexCoords[2]) * 0.065984;\n" \
		"	FragColor += texture(uTextureSampler, out_blurTexCoords[1]) * 0.028002;\n" \
		"	FragColor += texture(uTextureSampler, out_blurTexCoords[0]) * 0.0093;\n" \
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
	shaderProgramObject_vBlur = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(shaderProgramObject_vBlur, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(shaderProgramObject_vBlur, AMC_ATTRIBUTE_POSITION, "aPosition"); // address fixation 
	glBindAttribLocation(shaderProgramObject_vBlur, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord"); 

	glAttachShader(shaderProgramObject_vBlur, fragmentShaderObject); 

	// 3) tell to link shader objects to shader program objects 
	glLinkProgram(shaderProgramObject_vBlur); 

	// 4) check for link error log 
	status = 0; 
	infoLogLength = 0; 
	szInfoLog = 0; 
	glGetProgramiv(shaderProgramObject_vBlur, GL_LINK_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetProgramiv(shaderProgramObject_vBlur, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetProgramInfoLog(shaderProgramObject_vBlur, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "shader program object = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 

	// ----- SENDING DATA INTO UNIFORM ---------- 
	targetHeightUniform_vBlur = glGetUniformLocation(shaderProgramObject_vBlur, "uTargetHeight"); 
	textureSamplerUniform_vBlur = glGetUniformLocation(shaderProgramObject_vBlur, "uTextureSampler"); 
} 

void initTexturedQuadProgram(void) 
{
	void uninitialize(void); 

	// code 
	const GLchar* vertexShaderSourceCode = 
	"#version 460 core\n" \
	"in vec4 aPosition;\n" \
	"in vec2 aTexCoord;\n" \
	"out vec2 out_TexCoord;\n" \
	"void main(void) \n" \
	"{\n" \
	"gl_Position = aPosition;\n" \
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
	// (4) 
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
	shaderProgramObject_texturedQuad = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(shaderProgramObject_texturedQuad, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(shaderProgramObject_texturedQuad, AMC_ATTRIBUTE_POSITION, "aPosition"); 
	glBindAttribLocation(shaderProgramObject_texturedQuad, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord"); 

	glAttachShader(shaderProgramObject_texturedQuad, fragmentShaderObject); 

	// 3) tell to link shader objects to shader program objects 
	glLinkProgram(shaderProgramObject_texturedQuad); 

	// 4) check for link error log 
	status = 0; 
	infoLogLength = 0; 
	szInfoLog = 0; 
	glGetProgramiv(shaderProgramObject_texturedQuad, GL_LINK_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetProgramiv(shaderProgramObject_texturedQuad, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetProgramInfoLog(shaderProgramObject_texturedQuad, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "shader program object = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 

	// ----- SENDING DATA INTO UNIFORM ---------- 
	textureSamplerUniform_texturedQuad = glGetUniformLocation(shaderProgramObject_texturedQuad, "uTextureSampler"); 
} 

void initTexturedQuad(void) 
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
	glGenVertexArrays(1, &vao_texturedQuad); // vao-vertex array object 
	glBindVertexArray(vao_texturedQuad); 
	
	// position  
	glGenBuffers(1, &vbo_position_texturedQuad); 
	glBindBuffer(GL_ARRAY_BUFFER, vbo_position_texturedQuad); 
		glBufferData(GL_ARRAY_BUFFER, sizeof(rectangle_position), rectangle_position, GL_STATIC_DRAW); 
		glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL); 
		glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION); 
	glBindBuffer(GL_ARRAY_BUFFER, 0); 

	// texcoord 
	glGenBuffers(1, &vbo_texCoord_texturedQuad); 
	glBindBuffer(GL_ARRAY_BUFFER, vbo_texCoord_texturedQuad); 
		glBufferData(GL_ARRAY_BUFFER, sizeof(rectangle_texCoords), rectangle_texCoords, GL_STATIC_DRAW); 
		glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GL_FLOAT, GL_FALSE, 0, NULL); 
		glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD); 
	glBindBuffer(GL_ARRAY_BUFFER, 0); 

	glBindVertexArray(0); 
} 

void printGLInfo(void) 
{
	// variable declarations 
	GLint numExtensions, i; 

	// code 
	fprintf(gpFile, "OpenGL Vendor = %s\n", glGetString(GL_VENDOR)); 
	fprintf(gpFile, "OpenGL Renderer = %s\n", glGetString(GL_RENDERER));  
	fprintf(gpFile, "OpenGL Version = %s\n", glGetString(GL_VERSION)); 

	fprintf(gpFile, "GLSL Version = %s\n", glGetString(GL_SHADING_LANGUAGE_VERSION)); 

	// get number of extensions 
	glGetIntegerv(GL_NUM_EXTENSIONS, &numExtensions);  
	fprintf(gpFile, "Number of extensions = %d\n", numExtensions);  
	
	// print OpenGL extensions 
	// for(i = 0; i < numExtensions; ++i) 
	// {
	// 	fprintf(gpFile, "%s\n", glGetStringi(GL_EXTENSIONS, i)); 
	// } 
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

void display(void)
{
	// code
	// Clear OpenGL buffers
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	// =========== PASS1: HORIZONTAL BLUR (Output-> to FBO)============== 
	if(fbo_hBlur) 
	{
		glBindFramebuffer(GL_FRAMEBUFFER, fbo_hBlur); 
	} 

	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glViewport(0, 0, BLUR_FBO_WIDTH, BLUR_FBO_HEIGHT); 

	glUseProgram(shaderProgramObject_hBlur); 

	glUniform1i(targetWidthUniform_hBlur, winWidth); 

	// for texture 
	glActiveTexture(GL_TEXTURE0); 
	glBindTexture(GL_TEXTURE_2D, texture_scene.id); 
	glUniform1i(textureSamplerUniform_texturedQuad, 0); 

	glBindVertexArray(vao_texturedQuad); 
	glDrawArrays(GL_TRIANGLE_FAN, 0, 4); 
	glBindVertexArray(0); 

	glBindTexture(GL_TEXTURE_2D, 0); 

	glUseProgram(0); 

	if(fbo_hBlur) 
	{
		glBindFramebuffer(GL_FRAMEBUFFER, 0); 
	} 

	// ========== PASS2: VERTICAL BLUR (Output-> to FBO) =============== 

	if(fbo_vBlur) 
	{
		glBindFramebuffer(GL_FRAMEBUFFER, fbo_vBlur); 
	} 

	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glViewport(0, 0, BLUR_FBO_WIDTH, BLUR_FBO_HEIGHT); 

	glUseProgram(shaderProgramObject_vBlur); 

	glUniform1i(targetHeightUniform_vBlur, winHeight); 

	// for texture 
	glActiveTexture(GL_TEXTURE0); 
	glBindTexture(GL_TEXTURE_2D, fbo_texture_hBlur); 
	glUniform1i(textureSamplerUniform_texturedQuad, 0); 

	glBindVertexArray(vao_texturedQuad); 
	glDrawArrays(GL_TRIANGLE_FAN, 0, 4); 
	glBindVertexArray(0); 

	glBindTexture(GL_TEXTURE_2D, 0); 

	glUseProgram(0); 

	if(fbo_vBlur) 
	{
		glBindFramebuffer(GL_FRAMEBUFFER, 0); 
	} 

	// =========== OUTPUT: TESTING OF CREATED TEXTURE (Output-> to screen)=============== 

	// use shader program object 
	glUseProgram(shaderProgramObject_texturedQuad); 

	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); 

	// resize to compensate vblur's resize 
	resize(winWidth, winHeight); 

	// for texture 
	glActiveTexture(GL_TEXTURE0); 

	if(bBlur == 0) 
		glBindTexture(GL_TEXTURE_2D, texture_scene.id); 
	if(bBlur == 1) 
		glBindTexture(GL_TEXTURE_2D, fbo_texture_hBlur); 
	if(bBlur == 2) 
		glBindTexture(GL_TEXTURE_2D, fbo_texture_vBlur); 

	glUniform1i(textureSamplerUniform_texturedQuad, 0); 

	glBindVertexArray(vao_texturedQuad); 
	glDrawArrays(GL_TRIANGLE_FAN, 0, 4); 
	glBindVertexArray(0); 

	glBindTexture(GL_TEXTURE_2D, 0); 

	// unuse shader program object  
	glUseProgram(0); 

	// Swap the buffers
	SwapBuffers(ghdc);
}

void update(void)
{
	// code
}

void uninitialize(void)
{
	// function declarations
	void toggleFullScreen(void);
	void deleteTexture(Texture*); 

	// code
	// If iser is exiting FullScreen, then restore screen/window
	if ( gbFullScreen == TRUE)
	{
		toggleFullScreen();
	}
	gbFullScreen = FALSE;

	// free textures 
	deleteTexture(&texture_scene); 

	// free vbo 
	if(vbo_texCoord_texturedQuad) 
	{
		glDeleteBuffers(1, &vbo_texCoord_texturedQuad); 
		vbo_texCoord_texturedQuad = 0; 
	}
	if(vbo_position_texturedQuad) 
	{
		glDeleteBuffers(1, &vbo_position_texturedQuad); 
		vbo_position_texturedQuad = 0; 
	}

	// free vao 
	if(vao_texturedQuad) 
	{
		glDeleteVertexArrays(1, &vao_texturedQuad); 
		vao_texturedQuad = 0; 
	}

	// Detach, delete shader objects and delete shaderProgramObject 
	if(shaderProgramObject_texturedQuad) 
	{
		glUseProgram(shaderProgramObject_texturedQuad); 
		
		GLint numShaders; 
		glGetProgramiv(shaderProgramObject_texturedQuad, GL_ATTACHED_SHADERS, &numShaders); 
		if(numShaders > 0) 
		{
			GLuint* pShaders = (GLuint*)malloc(numShaders * sizeof(GLuint)); 
			if(pShaders != NULL) 
			{
				glGetAttachedShaders(shaderProgramObject_texturedQuad, numShaders, NULL, pShaders);
				
				for(GLint i = 0; i < numShaders; ++i) 
				{
					glDetachShader(shaderProgramObject_texturedQuad, pShaders[i]); 
					glDeleteShader(pShaders[i]); 
					pShaders[i] = 0; 
				}

				free(pShaders); 
				pShaders = 0; 
			}
		}

		glUseProgram(0); 
		glDeleteProgram(shaderProgramObject_texturedQuad);   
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

void deleteTexture(Texture* texture) 
{
	if(texture->id) 
	{
		glDeleteTextures(1, &texture->id); 
		texture->id = 0; 
	} 

	memset((void*)texture, 0, sizeof(Texture)); 
} 

