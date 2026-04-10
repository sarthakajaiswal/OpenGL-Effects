// Win32 headers
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

// Custom heander files
#include "OGL.h"

// OpenGL header files
#include <gl/glew.h> 	// this header file must be included before gl/GL.h 
#include <gl/GL.h> 

// used for Matrix and Transformation related mathematics 
// in vulkan, glm library is used for this purpose. | glm-> graphics library mathematics 
#include "vmath.h"  // v -> vermilion | framework used by RedBook" 
using namespace vmath; 

//OpenGL libraries
#pragma comment(lib, "glew32.lib") 
#pragma comment(lib, "opengl32.lib") 

// Macros
#define WIN_WIDTH 800
#define WIN_HEIGHT 600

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
	AMC_ATTRIBUTE_NORMAL, 
	AMC_ATTRIBUTE_ELEMENT
}; 

GLuint vao = 0; 
GLuint vbo_position = 0; 
GLuint vbo_normal = 0;  

GLuint modelMatrixUniform = 0; 
GLuint viewMatrixUniform = 0; 
GLuint projectionMatrixUniform = 0; 

GLuint laUniform = 0; 
GLuint ldUniform = 0; 
GLuint lsUniform = 0; 
GLuint lightPositionUniform = 0; 
GLuint lightConstantUniform = 0; 
GLuint lightLinearUniform = 0; 
GLuint lightQuadraticUniform = 0; 

GLuint kaUniform = 0; 
GLuint kdUniform = 0; 
GLuint ksUniform = 0; 
GLuint materialShininessUniform = 0; 

GLuint lKeyPressUniform = 0; 

mat4 perspectiveProjectionMatrix; // mat4 is in vmath.h | vmath::mat4 

// variables related to File I/O
char gszLogFileName[] = "Log.txt";
FILE *gpFile = NULL;

// Active Window related variables
BOOL gbActiveWindow = FALSE;

// Exit keypress related
BOOL gbEscapeKeyIsPressed = FALSE;

// light related variables 
BOOL bLight = FALSE; 

GLfloat lightAmbient[] = {0.0f, 0.0f, 0.0f, 1.0}; 
GLfloat lightDiffuse[] = {1.0f, 1.0f, 1.0f, 1.0f}; // white  
GLfloat lightSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f};
GLfloat lightPosition[] = {0.00, 4.20, -22.40, 1.0f}; 

GLfloat materialAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f}; 
GLfloat materialDiffuse[] = {0.5f, 0.2f, 0.7f, 1.0f}; 
GLfloat materialSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f}; 
GLfloat materialShininess = 56.0f; 

// global matrices 
mat4 viewMatrix = mat4::identity(); 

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
					TEXT("PointLight"),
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
		
		case 'L': 
		case 'l': 
			if(bLight == FALSE) 
			{
				bLight = TRUE; 
			}
			else 
			{
				bLight = FALSE; 
			}
			break;

		case 'a': 
			lightPosition[0] -= 0.1f; 
			break; 
		case 'A': 
			lightPosition[0] += 0.1f; 
			break; 
		case 'w': 
			lightPosition[1] -= 0.1f; 
			break; 
		case 'W': 
			lightPosition[1] += 0.1f; 
			break; 
		case 's': 
			lightPosition[2] -= 0.1f; 
			break; 
		case 'S': 
			lightPosition[2] += 0.1f; 
			break; 

		case 'p': 
			fprintf(gpFile, "lightposition = %.2f, %.2f, %.2f\n", lightPosition[0], lightPosition[1], lightPosition[2]); 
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

		ShowCursor(FALSE); 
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
	"#version 460 core\n" \
	
    "in vec4 aPosition;\n" \
	"in vec3 aNormal;\n" \
	"in vec2 aTexCoord;\n" \
	
	"out vec3 out_fragPosition;\n" \
	"out vec3 out_transformedNormal;\n" \
	"out vec3 out_lightDirection;\n" \
	"out vec3 out_viewDirection;\n" \

    "uniform mat4 uModelMatrix;\n" \
	"uniform mat4 uViewMatrix;\n" \
	"uniform mat4 uProjectionMatrix;\n" \
	"uniform vec3 uViewPosition;\n" \
	"uniform vec4 uLightPosition;\n" \

	"void main(void)\n" \
	"{\n" \
	"	 out_fragPosition = vec3(uModelMatrix * aPosition);\n" \

	"	out_lightDirection = uLightPosition.xyz - out_fragPosition;\n" \
	"	out_viewDirection = uViewPosition - out_fragPosition;\n" \

	"	mat3 normalMatrix = mat3(transpose(inverse(uModelMatrix)));\n" \
	"	out_transformedNormal = normalMatrix * aNormal;\n" \

	"	gl_Position = uProjectionMatrix * uViewMatrix * uModelMatrix * aPosition;\n" \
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
	
	"in vec3 out_transformedNormal;\n" \
	"in vec3 out_lightDirection;\n" \
	"in vec3 out_viewDirection;\n" \
	"in vec3 out_fragPosition;\n" \
	
	"uniform vec3 uLa;\n" \
	"uniform vec3 uLd;\n" \
	"uniform vec3 uLs;\n" \
	"uniform vec4 uLightPosition;\n" \
	"uniform float uLightConstant;\n" \
	"uniform float uLightLinear;\n" \
	"uniform float uLightQuadratic;\n" \

	"uniform vec3 uKa;\n" \
	"uniform vec3 uKd;\n" \
	"uniform vec3 uKs;\n" \
	"uniform float uMaterialShininess;\n" \

	"uniform int uLKeyIsPressed;\n" \
	
	"out vec4 FragColor;"
	
	"void main(void)\n" \
	"{\n" \
		"vec3 phong_ADS_light = vec3(0.0f, 0.0f, 0.0f);\n" \
		
		"if(uLKeyIsPressed == 1)\n" \
		"{\n" \
			"vec3 normalizedTransformedNormals = normalize(out_transformedNormal);\n" \
			"vec3 normalizedLightDirection = normalize(out_lightDirection);\n" \
			"vec3 normalizedViewerVector = normalize(out_viewDirection);\n" \
			
			"vec3 ambientLight = uLa * uKa;\n" \
			
			"vec3 diffuseLight = uLd * uKd * max(dot(normalizedLightDirection, normalizedTransformedNormals), 0.0);\n" \
			
			"vec3 reflectionVector = reflect(-normalizedLightDirection, normalizedTransformedNormals);\n" \
			"float spec = pow(max(dot(normalizedViewerVector, reflectionVector), 0.0), uMaterialShininess);\n" \
			"vec3 specularLight = uLs * uKs * spec;\n" \
			// // TakenFromAI: specular is very big when light comes closer (class Phong model flaw), following code is trick for it 
			// "float NdotL = max(dot(normalizedTransformedNormals, normalizedLightDirection), 0.0);\n" \
			// "spec = spec * NdotL;\n" \
			
			"float distance = length(vec3(uLightPosition.xyz) - out_fragPosition);\n" \
			"float attenuation = 1.0/(uLightConstant + uLightLinear * distance + uLightQuadratic * (distance * distance));\n" \
			"ambientLight = ambientLight * attenuation;\n" \
			"diffuseLight = diffuseLight * attenuation;\n" \
			"specularLight = specularLight * attenuation;\n" \

			"phong_ADS_light = ambientLight + diffuseLight + specularLight;\n" \
		"}\n" \
		"else\n" \
		"{\n" \
			"phong_ADS_light = vec3(1.0f, 1.0f, 1.0f);\n" \
		"}\n" \
	
		"FragColor = vec4(phong_ADS_light, 1.0f);\n" \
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
	shaderProgramObject = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(shaderProgramObject, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_POSITION, "aPosition"); 
	glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_NORMAL, "aNormal");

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
	modelMatrixUniform = glGetUniformLocation(shaderProgramObject, "uModelMatrix"); 
	viewMatrixUniform = glGetUniformLocation(shaderProgramObject, "uViewMatrix"); 
	projectionMatrixUniform = glGetUniformLocation(shaderProgramObject, "uProjectionMatrix"); 
	
	laUniform = glGetUniformLocation(shaderProgramObject, "uLa"); 
	ldUniform = glGetUniformLocation(shaderProgramObject, "uLd"); 
	lsUniform = glGetUniformLocation(shaderProgramObject, "uLs");
	lightPositionUniform = glGetUniformLocation(shaderProgramObject, "uLightPosition"); 
	lightConstantUniform = glGetUniformLocation(shaderProgramObject, "uLightConstant");
	lightLinearUniform = glGetUniformLocation(shaderProgramObject, "uLightLinear");
	lightQuadraticUniform = glGetUniformLocation(shaderProgramObject, "uLightQuadratic");

	kaUniform = glGetUniformLocation(shaderProgramObject, "uKa"); 
	kdUniform = glGetUniformLocation(shaderProgramObject, "uKd"); 
	ksUniform = glGetUniformLocation(shaderProgramObject, "uKs");
	materialShininessUniform = glGetUniformLocation(shaderProgramObject, "uMaterialShininess"); 

	lKeyPressUniform = glGetUniformLocation(shaderProgramObject, "uLKeyIsPressed"); 

	const GLfloat cube_vertices[] = 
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

	const GLfloat cube_normals[] = {
		// front surface
		0.0f,  0.0f,  1.0f, // top-right of front
		0.0f,  0.0f,  1.0f, // top-left of front
		0.0f,  0.0f,  1.0f, // bottom-left of front
		0.0f,  0.0f,  1.0f, // bottom-right of front

		// right surface
		1.0f,  0.0f,  0.0f, // top-right of right
		1.0f,  0.0f,  0.0f, // top-left of right
		1.0f,  0.0f,  0.0f, // bottom-left of right
		1.0f,  0.0f,  0.0f, // bottom-right of right

		// back surface
		0.0f,  0.0f, -1.0f, // top-right of back
		0.0f,  0.0f, -1.0f, // top-left of back
		0.0f,  0.0f, -1.0f, // bottom-left of back
		0.0f,  0.0f, -1.0f, // bottom-right of back

		// left surface
		-1.0f,  0.0f,  0.0f, // top-right of left
		-1.0f,  0.0f,  0.0f, // top-left of left
		-1.0f,  0.0f,  0.0f, // bottom-left of left
		-1.0f,  0.0f,  0.0f, // bottom-right of left

		// top surface
		0.0f,  1.0f,  0.0f, // top-right of top
		0.0f,  1.0f,  0.0f, // top-left of top
		0.0f,  1.0f,  0.0f, // bottom-left of top
		0.0f,  1.0f,  0.0f, // bottom-right of top

		// bottom surface
		0.0f, -1.0f,  0.0f, // top-right of bottom
		0.0f, -1.0f,  0.0f, // top-left of bottom
		0.0f, -1.0f,  0.0f, // bottom-left of bottom
		0.0f, -1.0f,  0.0f, // bottom-right of bottom
	}; 

	// vertex array object for arrays of vertex attributes 
	glGenVertexArrays(1, &vao); // vao-vertex array object 
	glBindVertexArray(vao); 
	
	// position 
	glGenBuffers(1, &vbo_position);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_position);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cube_vertices), cube_vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // normal vbo
    glGenBuffers(1, &vbo_normal);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_normal);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cube_normals), cube_normals, GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_NORMAL, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_NORMAL);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

	glBindVertexArray(0); 

	// depth related code 
	glClearDepth(1.0f); 
	glEnable(GL_DEPTH_TEST); 
	glDepthFunc(GL_LEQUAL); 

	// Instruct OpenGl to choose the colour to clear the screen
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

	perspectiveProjectionMatrix = mat4::identity(); /* analogous to glLoadIndentity() in FFP */

	// Warmup resize
	resize(WIN_WIDTH, WIN_HEIGHT);
		
	viewMatrix = mat4::identity(); 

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
	for(i = 0; i < numExtensions; ++i) 
	{
		fprintf(gpFile, "%s\n", glGetStringi(GL_EXTENSIONS, i)); 
	} 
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

float angleCube = 0.0f; 

void display(void)
{
	// function prototypes 
	void renderCube(void); 
	void renderLightSource(void); 

	// code
	// Clear OpenGL buffers
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	renderCube(); 
	renderLightSource(); 

	// Swap the buffers
	SwapBuffers(ghdc);
}

void renderCube(void) 
{
	// use shader program object 
	glUseProgram(shaderProgramObject); 

	// transformation
	mat4 modelMatrix = mat4::identity(); 
	
	// glTranslatef(); 
	mat4 translationMatrix = mat4::identity(); 
	translationMatrix = vmath::translate(0.0f, -8.0f, -40.0f); 
	
	// mat4 rotationMatrixX = mat4::identity(); 
	// rotationMatrixX = rotate(angleCube, 1.0f, 0.0f, 0.0f); 
	// mat4 rotationMatrixY = mat4::identity(); 
	// rotationMatrixY = rotate(angleCube, 0.0f, 0.0f, 1.0f); 
	mat4 rotationMatrix = mat4::identity(); 
	// rotationMatrix = rotationMatrixX * rotationMatrixY; 

	mat4 scaleMatrix = mat4::identity(); 
	scaleMatrix = scale(20.0f, 1.0f, 20.0f); 

	modelMatrix = translationMatrix * scaleMatrix * rotationMatrix; 

	mat4 modelViewProjectionMatrix = mat4::identity(); 
	modelViewProjectionMatrix = perspectiveProjectionMatrix * viewMatrix * modelMatrix;  
	
	// send this matrix to vertex shader in uniform 
	glUniformMatrix4fv(modelMatrixUniform, 1, GL_FALSE, modelMatrix); 
	glUniformMatrix4fv(viewMatrixUniform, 1, GL_FALSE, viewMatrix); 
	glUniformMatrix4fv(projectionMatrixUniform, 1, GL_FALSE, perspectiveProjectionMatrix); 

	// bind with vao 
	glBindVertexArray(vao); // cassett chalu krne 
	
	if(bLight == TRUE) 
	{
		glUniform3fv(laUniform, 1, lightAmbient); 
		glUniform3fv(ldUniform, 1, lightDiffuse); 
		glUniform3fv(lsUniform, 1, lightSpecular); 
		glUniform4fv(lightPositionUniform, 1, lightPosition); 
		glUniform1f(lightConstantUniform, 1.0f); 
		glUniform1f(lightLinearUniform, 0.09); 
		glUniform1f(lightQuadraticUniform, 0.032); 

		glUniform3fv(kaUniform, 1, materialAmbient); 
		glUniform3fv(kdUniform, 1, materialDiffuse); 
		glUniform3fv(ksUniform, 1, materialSpecular); 
		glUniform1f(materialShininessUniform, materialShininess); 

		glUniform1i(lKeyPressUniform, 1); 
	}
	else 
	{
		glUniform1i(lKeyPressUniform, 0); 
	}

	// draw the vertex arrays 
	glBindVertexArray(vao); 
	glDrawArrays(GL_TRIANGLE_FAN, 0, 4); 
	glDrawArrays(GL_TRIANGLE_FAN, 4, 4); 
	glDrawArrays(GL_TRIANGLE_FAN, 8, 4); 
	glDrawArrays(GL_TRIANGLE_FAN, 12, 4); 
	glDrawArrays(GL_TRIANGLE_FAN, 16, 4); 
	glDrawArrays(GL_TRIANGLE_FAN, 20, 4); 
	glBindVertexArray(0); 

	// unuse shader program object  
	glUseProgram(0); 
} 

void renderLightSource(void) 
{
	// use shader program object 
	glUseProgram(shaderProgramObject); 

	// transformation
	mat4 modelMatrix = mat4::identity(); 
	mat4 viewMatrix = mat4::identity(); 
	
	// glTranslatef(); 
	mat4 translationMatrix = mat4::identity(); 
	translationMatrix = vmath::translate(lightPosition[0], lightPosition[1], lightPosition[2]); 
	
	mat4 scaleMatrix = vmath::scale(0.25f, 0.25f, 0.25f); 

	modelMatrix = translationMatrix * scaleMatrix; 

	mat4 modelViewProjectionMatrix = mat4::identity(); 
	modelViewProjectionMatrix = perspectiveProjectionMatrix * viewMatrix * modelMatrix;  
	
	// send this matrix to vertex shader in uniform 
	glUniformMatrix4fv(modelMatrixUniform, 1, GL_FALSE, modelMatrix); 
	glUniformMatrix4fv(viewMatrixUniform, 1, GL_FALSE, viewMatrix); 
	glUniformMatrix4fv(projectionMatrixUniform, 1, GL_FALSE, perspectiveProjectionMatrix); 

	// bind with vao 
	glBindVertexArray(vao); // cassett chalu krne 
	
	glUniform1i(lKeyPressUniform, 0); 

	// draw the vertex arrays 
	glBindVertexArray(vao); 
	glDrawArrays(GL_TRIANGLE_FAN, 0, 4); 
	glDrawArrays(GL_TRIANGLE_FAN, 4, 4); 
	glDrawArrays(GL_TRIANGLE_FAN, 8, 4); 
	glDrawArrays(GL_TRIANGLE_FAN, 12, 4); 
	glDrawArrays(GL_TRIANGLE_FAN, 16, 4); 
	glDrawArrays(GL_TRIANGLE_FAN, 20, 4); 
	glBindVertexArray(0); 

	// unuse shader program object  
	glUseProgram(0); 
} 

void update(void)
{
	// code
	angleCube += 0.01f; 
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

	// free vbo 
	if(vbo_normal) 
	{
		glDeleteBuffers(1, &vbo_normal); 
		vbo_normal = 0; 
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
