// Win32 headers
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

#include <chrono> 

// Custom heander files
#include "OGL.h"

// OpenGL header files
#include <gl/glew.h> 	// this header file must be included before gl/GL.h 
#include <gl/GL.h> 

#include "vmath.h" 
using namespace vmath; 

//OpenGL libraries
#pragma comment(lib, "glew32.lib") 
#pragma comment(lib, "opengl32.lib") 

// Macros
#define WIN_WIDTH 800
#define WIN_HEIGHT 600

#define NUM_STARS 500 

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

// shader related variables 
GLuint shaderProgramObject; 

enum 
{
	AMC_ATTRIBUTE_POSITION = 0, 
	AMC_ATTRIBUTE_TEXCOORD, // (1) 
}; 

GLuint vao = 0;

// variables for texture 
GLuint vbo_position = 0; 
GLuint vbo_texCoord = 0;

GLuint mvpMatrixUniform = 0; 
GLuint timeUniform = 0; 

mat4 perspectiveProjectionMatrix; 

double startTime;

struct star{
	vec3 position; 
}; 

struct star* starPoints = NULL; 

// variables related to File I/O
char gszLogFileName[] = "Log.txt";
FILE *gpFile = NULL;

// Active Window related variables
BOOL gbActiveWindow = FALSE;

// Exit keypress related
BOOL gbEscapeKeyIsPressed = FALSE;

// (2) 
// variables for textures 
GLuint texture_star = 0; 
GLuint textureSamplerUniform = 0; 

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
	BOOL loadGLTexture(GLuint*, TCHAR[]); 
	int initStarPoints(void); 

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

	// printGLInfo();
	
	// ================= vertex shader ======================= 
	// 1) Write the shader source code 
	const GLchar* vertexShaderSourceCode = 
	// (3) 
	"#version 460 core\n" \

	"in vec4 aPosition;\n" \
	
	"uniform mat4 uMVPMatrix;\n" \
	"uniform float uTime;\n" \

	"void main(void) \n" \
	"{\n" \
	"	vec4 newVertex = aPosition;\n" \
	"	newVertex.z += uTime;\n" \
	"	newVertex.z = fract(newVertex.z);\n" \

	"	float size = (50.0 * newVertex.z * newVertex.z);\n" \

	"	newVertex.z = (999.9 * newVertex.z) - 1000.0;\n" \

	"	gl_Position = uMVPMatrix * newVertex;\n" \
	"	gl_PointSize = size;\n" \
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

	"uniform sampler2D uTextureSampler;"
	
	"out vec4 FragColor;" \
	
	"void main(void)\n" \
	"{\n" \
	"FragColor = texture(uTextureSampler, gl_PointCoord);\n" \
	"}\n"; 	

	/*
		In FFP: 
		
		1) get image dimension and data 
		2) texture ks waprav, he parameters waprun sangitl 
			glTexParameteri() 
		3) gluBuild2DMipmaps() dware dilelya parameters nusaar 
			texture banwlya jaate 
			
			what gluBuild2DMipmaps() do? 
			-> internally calls textureSampler, this 
			texturesampler takes texcoors and samples the texture. 

			this is done by texture() in PP. 
	*/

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
	shaderProgramObject = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(shaderProgramObject, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_POSITION, "aPosition"); // address fixation 
	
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
	mvpMatrixUniform = glGetUniformLocation(shaderProgramObject, "uMVPMatrix"); 
	textureSamplerUniform = glGetUniformLocation(shaderProgramObject, "uTextureSampler"); 
	timeUniform = glGetUniformLocation(shaderProgramObject, "uTime"); 

	// fill starPoints array 
	initStarPoints(); 
	
	// provide vertex position, color, normal, texCoord, etc... 
	glGenVertexArrays(1, &vao); // vao-vertex array object 
	glBindVertexArray(vao); 
	
	// position  
	glGenBuffers(1, &vbo_position); 
	glBindBuffer(GL_ARRAY_BUFFER, vbo_position); 
		glBufferData(GL_ARRAY_BUFFER, NUM_STARS * sizeof(struct star), starPoints, GL_STATIC_DRAW); 
		glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL); 
		glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION); 
	glBindBuffer(GL_ARRAY_BUFFER, 0); 

	glBindVertexArray(0); 

	// depth related code 
	glClearDepth(1.0f); 
	glEnable(GL_DEPTH_TEST); 
	glDepthFunc(GL_LEQUAL); 

	// Instruct OpenGl to choose the colour to clear the screen 
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

	// load textures 
	if(loadGLTexture(&texture_star, MAKEINTRESOURCE(IDBITMAP_STAR)) == FALSE) 
	{
		fprintf(gpFile, "loadGLTexture() failed to create smiley texture\n"); 
		return (-7); 
	}

	perspectiveProjectionMatrix = mat4::identity(); 

	startTime = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count(); 

	// Warmup resize
	resize(WIN_WIDTH, WIN_HEIGHT);
		
	return (0);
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

int seed = 9876543210;
float random_float() 
{
	float res; 
	unsigned int tmp; 

	seed *= 16807; 
	tmp = seed ^ (seed >> 4) ^ (seed << 15); 

	*((unsigned int*)&res) = (tmp >> 9) | 0x3F800000; 

	return (res - 1.0f); 
} 

int initStarPoints(void) 
{ 
	starPoints = (star*)malloc(sizeof(struct star) * NUM_STARS); 

	for(int i = 0; i < NUM_STARS; ++i) 
	{
		starPoints[i].position[0] = (random_float() * 2.0f - 1.0f) * 100.0f; 
		starPoints[i].position[1] = (random_float() * 2.0f - 1.0f) * 100.0f; 
		starPoints[i].position[2] = random_float(); 
	} 

	return (0); 
}  

BOOL loadGLTexture(GLuint* texture, TCHAR imageResourceID[]) 
{
	// variable declarations 
	HBITMAP hBitmap = NULL; 
	BITMAP bmp; 
	BOOL bResult = FALSE; 

	// code 
	// load the bitmap as image 	
	hBitmap = (HBITMAP)LoadImage(			/* value is typecasted accordingly this function can load various types of images, here we are loading bitmap so return */ 
					GetModuleHandle(NULL), 	/* hInstance, passing NULL to this function return handle to current instance */
					imageResourceID, 
					IMAGE_BITMAP, 			/* je image load krachi aahe tyacha type */
					0, 0,  					/* width and height pf image width and height is given ONLY when the image is of icon or cursor */
					LR_CREATEDIBSECTION 	/* LR -> load resource, DIB -> device independent bitmap | mazya image cha dib tayar krun load kr */
				); 
	if(hBitmap)
	{
		bResult = TRUE; 

		// get bitmap structure from the loaded bitmap image 
		GetObject(hBitmap, sizeof(BITMAP), &bmp); 

		// generate OpenGL texture object 
		glGenTextures(1, texture); // ya function ne rikama texture tayar hoto 
				// 1 -> kiti texture generate krache aahe 
				// texture -> generate kelela texture kuthe thewaycha  

		// bind to newly created empty texture object 
		glBindTexture(
			GL_TEXTURE_2D, 	/* bind kuth kru */
			*texture		/* bind kunala kru */
		); 

		// unpack the image in memory for faster loading 
		glPixelStorei(GL_UNPACK_ALIGNMENT, 4); 	/* 1 -> memory madhe image unpack kr ani alignment krun thev */
												/* 2 -> 4 ne alignment kr */
		// texture ks pahije he sangane
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); 
												/* 
													glTexParameteri -> texture che parameter set krne 
													gl_Texture_2d -> jya texture baddal bolto aahe to texture kute bind kela aahe 
													mag -> object magnification/jawal asel tevha cha texture 
													gl_linear -> high quality cha de 
												*/ 
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); 
												/*
													min -> minification
													gl_linear_mipmap_linear -> mipmapping sathi garjecha aahe tevdhach linear kr  
												*/
		
		/* we are not using glu functions, so not gluBuild2DMipMaps() */
		/* gluBuild2DMipmap = glTexImage2D() + glGenerateMipmap()*/
		glTexImage2D(
			GL_TEXTURE_2D, 
			0, 
			GL_RGB, 
			bmp.bmWidth, 
			bmp.bmHeight, 
			0, 
			GL_BGR_EXT, 
			GL_UNSIGNED_BYTE, 
			bmp.bmBits
		);
		glGenerateMipmap(GL_TEXTURE_2D);  

		glBindTexture(GL_TEXTURE_2D, 0); 
		DeleteObject(hBitmap); 
		hBitmap = NULL; 
	}

	// gen - bind - unbind triplet 

	return (bResult); 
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
		1000.f // far  
	); 
}

void display(void)
{
	// code
	// Clear OpenGL buffers
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	// use shader program object 
	glUseProgram(shaderProgramObject); 

	glEnable(GL_POINT_SPRITE); 
	glEnable(GL_TEXTURE_2D); 
	glEnable(GL_PROGRAM_POINT_SIZE); 
	glEnable(GL_BLEND); 
	glBlendFunc(GL_ONE, GL_ONE); 

	// ------------ PYRAMID ------------- 
	// transformation 
	mat4 modelViewMatrix = mat4::identity(); 
	
	mat4 translationMatrix = mat4::identity(); 
	translationMatrix = vmath::translate(0.0f, 0.0f, -6.0f);

	modelViewMatrix = translationMatrix; // order is very important 

	mat4 modelViewProjectionMatrix = mat4::identity(); 
	modelViewProjectionMatrix = perspectiveProjectionMatrix * modelViewMatrix;  
	
	glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, modelViewProjectionMatrix);  

	double currentTime = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count(); 
	double deltaTime = (currentTime-startTime)/1000.0; 
	deltaTime = deltaTime * 0.1; 
	deltaTime = deltaTime - floor(deltaTime); 

	glUniform1f(timeUniform, deltaTime); 

	// for texture 
	glActiveTexture(GL_TEXTURE0); // konta shader active aahe -> GL_TECTURE_2D la 
	glBindTexture(GL_TEXTURE_2D, texture_star); 

	glTexEnvi(GL_POINT_SPRITE, GL_COORD_REPLACE, GL_TRUE); 

	glUniform1i(textureSamplerUniform, 0); 

	glBindVertexArray(vao); 
	glDrawArrays(GL_POINTS, 0, NUM_STARS); 
	glBindVertexArray(0); 

	glBindTexture(GL_TEXTURE_2D, 0); 

	// unuse shader program object  
	glUseProgram(0); 

	glDisable(GL_POINT_SPRITE); 
	glDisable(GL_PROGRAM_POINT_SIZE); 
	glDisable(GL_BLEND); 
	glDisable(GL_TEXTURE_2D); 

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

	// code

	// If iser is exiting FullScreen, then restore screen/window
	if ( gbFullScreen == TRUE)
	{
		toggleFullScreen();
	}
	gbFullScreen = FALSE;

	// free textures 
	if(texture_star) 
	{
		glDeleteTextures(1, &texture_star); 
		texture_star = 0;  
	}

	// free vbo 
	if(vbo_texCoord) 
	{
		glDeleteBuffers(1, &vbo_texCoord); 
		vbo_texCoord = 0; 
	}
	if(vbo_position) 
	{
		glDeleteBuffers(1, &vbo_position); 
		vbo_position = 0; 
	}

	// free vao 
	if(vao) 
	{
		glDeleteVertexArrays(1, &vao); 
		vao = 0; 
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
