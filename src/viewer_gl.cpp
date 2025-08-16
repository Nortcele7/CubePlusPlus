#include "viewer.h"
#include "virtual_rotate.hpp"
#include <memory>
#include <chrono>
#include <tuple>
#include <queue>
#include <algorithm>
#define GLFW_INCLUDE_GL3
#define GLFW_INCLUDE_GLEXT
#include <GLFW/glfw3.h>

// Define missing constants for older GLFW versions
#ifndef GLFW_FALSE
#define GLFW_FALSE 0
#endif

#ifndef GLFW_TRUE
#define GLFW_TRUE 1
#endif

// Define missing OpenGL constants
#ifndef GL_MULTISAMPLE
#define GL_MULTISAMPLE 0x809D
#endif

namespace rubik_cube
{

namespace __viewer_gl_impl
{

class rotate_manager_t
{
	typedef std::chrono::system_clock clock_type;
	std::chrono::time_point<clock_type> t_s;
	double t;
	bool active;
public:
	rotate_manager_t() : active(false) {}

	decltype(t_s) now()
	{
		return clock_type::now();
	}

	bool is_active()
	{
		return active;
	}

	double get()
	{
		std::chrono::duration<double> rate = now() - t_s;
		double r = rate.count() / t;
		if(r >= 1.0) active = false;
		return r;
	}

	void set(double duration)
	{
		t_s = now();
		t = duration;
		active = true;
	}
};

class viewer_gl : public viewer_t
{
public:
	viewer_gl();
	~viewer_gl() = default;
public:
	void run();
	bool init(int&, char**&);
	void set_cube(const cube_t&);
//	void set_cube(const cube4_t&);
	void set_rotate_duration(double);
	void add_rotate(face_t::face_type, int);
	void add_rotate(face_t::face_type, int, int);
	void set_interactive_mode(bool enabled);
	void set_algorithm(std::shared_ptr<algo_t> algorithm);
	void solve_current_state();
public:
	static void on_resize(GLFWwindow*, int, int);
	static void on_mouse_button(GLFWwindow*, int, int, int);
	static void on_mouse_move(GLFWwindow*, double, double);
	static void on_key(GLFWwindow*, int, int, int, int);
private:
	template<typename CubeType>
	void draw_cube(const CubeType&);
	void draw_block(GLfloat x, GLfloat y, GLfloat z, GLfloat size, block_t, GLenum);
	void update_rotate();
	void set_color(int);
	void handle_face_click(double mouse_x, double mouse_y);
private:
	// face_type, depth, cnt
	typedef std::tuple<face_t::face_type, int, int> rotate_que_t;
	std::queue<rotate_que_t> rotate_que;

	int rotate_mask[3];
	GLfloat rotate_deg, rotate_vec;
	rotate_manager_t rotate_manager;
	double rotate_duration;

	virtual_ball_t vball;

	int cube_size;
	cube_t cube;
//	cube4_t cube4;

	GLFWwindow* window;
	bool interactive_mode;
	bool ctrl_pressed;
	std::shared_ptr<algo_t> algorithm;
};

viewer_gl::viewer_gl() 
{
	window = nullptr;
	cube_size = 3;
	rotate_duration = 1;
	rotate_deg = rotate_vec = 0;
	interactive_mode = false;
	ctrl_pressed = false;
	std::fill(rotate_mask, rotate_mask + 3, -1);
}

bool viewer_gl::init(int&, char**&)
{
	if(!glfwInit())
		return false;

	glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
	glfwWindowHint(GLFW_SAMPLES, 4);

	window = glfwCreateWindow(600, 600, "Rubik's Cube", NULL, NULL);
	if(!window)
	{
		glfwTerminate();
		return false;
	}

	glfwSetWindowUserPointer(window, this);
	glfwSetWindowSizeCallback(window, on_resize);
	glfwSetCursorPosCallback(window, on_mouse_move);
	glfwSetMouseButtonCallback(window, on_mouse_button);
	glfwSetKeyCallback(window, on_key);

	glfwMakeContextCurrent(window);
	glEnable(GL_MULTISAMPLE);
	glEnable(GL_DEPTH_TEST);

	vball.set_rotate(45, { -1, 1, 0 } );

	return true;
}

void viewer_gl::run()
{
	while(!glfwWindowShouldClose(window))
	{
		glfwPollEvents();

		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		update_rotate();
		if(cube_size == 3)
			draw_cube(cube);
		// else draw_cube(cube4);

		glfwSwapBuffers(window);
	}

	glfwTerminate();
}

void viewer_gl::set_cube(const cube_t& cube)
{
	cube_size = 3;
	this->cube = cube;
}

void viewer_gl::set_cube(const cube4_t& cube)
// void viewer_gl::set_cube(const cube4_t& cube)
// {
//	cube_size = 4;
//	this->cube4 = cube;
// }

void viewer_gl::add_rotate(face_t::face_type type, int cnt)
{
	add_rotate(type, 1, cnt);
}

void viewer_gl::add_rotate(face_t::face_type type, int depth, int cnt)
{
	rotate_que.push( { type, depth, cnt % 4 } );
}

void viewer_gl::update_rotate()
{
	if(rotate_que.empty())
		return;

	face_t::face_type ftype;
	int depth, cnt;
	std::tie(ftype, depth, cnt) = rotate_que.front();

	if(!rotate_manager.is_active())
	{
		rotate_manager.set(rotate_duration);
		std::fill(rotate_mask, rotate_mask + 3, -1);

		rotate_vec = cnt < 0 ? -1 : 1;

		switch(ftype)
		{
		case face_t::top:
			rotate_mask[0] = cube_size - depth;
			break;
		case face_t::bottom:
			rotate_mask[0] = depth - 1;
			rotate_vec = -rotate_vec;
			break;
		case face_t::left:
			rotate_mask[2] = depth - 1;
			rotate_vec = -rotate_vec;
			break;
		case face_t::right:
			rotate_mask[2] = cube_size - depth;
			break;
		case face_t::front:
			rotate_mask[1] = cube_size - depth;
			rotate_vec = -rotate_vec;
			break;
		case face_t::back:
			rotate_mask[1] = depth - 1;
			break;
		}
	}

	double rate = rotate_manager.get();
	rotate_deg = std::abs(cnt) * 90.0 * rate;

	if(!rotate_manager.is_active())
	{
		std::fill(rotate_mask, rotate_mask + 3, -1);
		if(cube_size == 3) {
			cube.rotate(ftype, cnt);
		// } else {
		//	cube4.rotate(ftype, depth, cnt);
		// }
		rotate_que.pop();
		
		// Print the move that was just executed
		if(interactive_mode) {
			printf("%c", "UDFBLR"[int(ftype)]);
			if(cnt == 2) printf("2");
			else if(cnt == 3) printf("'");
			printf(" ");
			fflush(stdout);
		}
	}
}

void viewer_gl::set_color(int type)
{
	static const GLfloat colors[7][3] = 
		{ { 0.0f, 1.0f, 0.0f }, // top    (green)
		  { 0.3f, 0.3f, 1.0f }, // bottom (blue)
		  { 1.0f, 0.3f, 0.3f }, // front  (red)
		  { 1.0f, 0.5f, 0.0f }, // back   (orange)
		  { 1.0f, 1.0f, 0.0f }, // left   (yellow)
		  { 1.0f, 1.0f, 1.0f }, // right  (white)
		  { 0.0f, 0.0f, 0.0f }  // frame
		};

	const GLfloat *C = colors[type];
	glColor3f(C[0], C[1], C[2]);
}

void viewer_gl::set_rotate_duration(double sec)
{
	rotate_duration = sec;
}

void viewer_gl::set_interactive_mode(bool enabled)
{
	interactive_mode = enabled;
}

void viewer_gl::set_algorithm(std::shared_ptr<algo_t> algo)
{
	algorithm = algo;
}

void viewer_gl::solve_current_state()
{
	if (!algorithm) {
		printf("No algorithm set! Cannot solve.\n");
		return;
	}
	
	printf("Solving current cube state...\n");
	
	cube_t current_cube = cube_size == 3 ? cube : cube_t(); // For now, only support 3x3
	move_seq_t solution = algorithm->solve(current_cube);
	
	printf("Solution found: ");
	for(const auto& move : solution)
	{
		printf("%c", "UDFBLR"[int(move.first)]);
		if(move.second == 2) printf("2");
		else if(move.second == 3) printf("'");
		printf(" ");
	}
	printf("(%d moves)\n", (int)solution.size());
	
	// Add solution moves to animation queue
	for(const auto& move : solution)
	{
		add_rotate(move.first, move.second);
	}
}

void viewer_gl::handle_face_click(double mouse_x, double mouse_y)
{
	if (!interactive_mode) return;
	
	// Convert mouse coordinates to face selection
	// This is a simplified version - you could implement ray-casting for more precision
	double center_x = 0.5, center_y = 0.5;
	double dx = mouse_x - center_x;
	double dy = mouse_y - center_y;
	
	face_t::face_type face;
	
	// Determine which face based on mouse position relative to cube center
	if (std::abs(dx) > std::abs(dy)) {
		if (dx > 0) face = face_t::right;  // R
		else face = face_t::left;          // L
	} else {
		if (dy < 0) face = face_t::top;    // U (inverted Y)
		else face = face_t::bottom;        // D
	}
	
	// Default to front face if near center
	if (std::abs(dx) < 0.1 && std::abs(dy) < 0.1) {
		face = face_t::front; // F
	}
	
	int rotation_count = ctrl_pressed ? 3 : 1; // Counter-clockwise if Ctrl held
	add_rotate(face, rotation_count);
	
	printf("Face clicked: %c%s\n", "UDFBLR"[int(face)], ctrl_pressed ? "'" : "");
}

void viewer_gl::draw_block(GLfloat x, GLfloat y, GLfloat z, GLfloat s, block_t color, GLenum type)
{
	set_color(color.back);
	glBegin(type);
		glVertex3f(x,     y,     z);
		glVertex3f(x,     y + s, z);
		glVertex3f(x + s, y + s, z);
		glVertex3f(x + s, y,     z);
	glEnd();

	set_color(color.front);
	glBegin(type);
		glVertex3f(x,     y,     z - s);
		glVertex3f(x,     y + s, z - s);
		glVertex3f(x + s, y + s, z - s);
		glVertex3f(x + s, y,     z - s);
	glEnd();

	set_color(color.top);
	glBegin(type);
		glVertex3f(x,     y + s, z);
		glVertex3f(x + s, y + s, z);
		glVertex3f(x + s, y + s, z - s);
		glVertex3f(x,     y + s, z - s);
	glEnd();

	set_color(color.bottom);
	glBegin(type);
		glVertex3f(x,     y, z);
		glVertex3f(x + s, y, z);
		glVertex3f(x + s, y, z - s);
		glVertex3f(x,     y, z - s);
	glEnd();

	set_color(color.left);
	glBegin(type);
		glVertex3f(x, y,     z);
		glVertex3f(x, y + s, z);
		glVertex3f(x, y + s, z - s);
		glVertex3f(x, y,     z - s);
	glEnd();

	set_color(color.right);
	glBegin(type);
		glVertex3f(x + s, y,     z);
		glVertex3f(x + s, y + s, z);
		glVertex3f(x + s, y + s, z - s);
		glVertex3f(x + s, y,     z - s);
	glEnd();
}

template<typename CubeType>
void viewer_gl::draw_cube(const CubeType& cube)
{
	class rotate_guard
	{
		bool is_rotated;
	public:
		rotate_guard(int mask, int real, GLfloat deg, GLfloat X, GLfloat Y, GLfloat Z)
		{
			if(mask == real)
			{
				is_rotated = true;
				glPushMatrix();
				glRotatef(deg, X, Y, Z);
			} else is_rotated = false;
		}

		~rotate_guard()
		{
			if(is_rotated)
				glPopMatrix();
		}
	};

	GLfloat size = 0.8f / cube_size;

	glPushMatrix();

	vball.rotate();
	glLineWidth(1.5f);

	GLfloat base = -size * cube_size * 0.5f, x, y, z;
	x = y = base, z = -base;

	for(int i = 0; i != cube_size; ++i, y += size, x = base, z = -base)
	{
		rotate_guard _guard(rotate_mask[0], i, rotate_deg, 0, rotate_vec, 0);
		for(int j = 0; j != cube_size; ++j, z -= size, x = base)
		{
			rotate_guard _guard(rotate_mask[1], j, rotate_deg, 0, 0, rotate_vec);
			for(int k = 0; k != cube_size; ++k, x += size)
			{
				rotate_guard _guard(rotate_mask[2], k, rotate_deg, rotate_vec, 0, 0);
				draw_block(x, y, z, size, cube.getBlock(i, j, k), GL_QUADS);
				draw_block(x, y, z, size, { 6, 6, 6, 6, 6, 6 }, GL_LINE_LOOP);
			}
		}
	}

	glPopMatrix();
}

void viewer_gl::on_resize(GLFWwindow* window, int w, int h)
{
	glfwMakeContextCurrent(window);

	glViewport(0, 0, w, h);
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	glOrtho(-1.0, 1.0, -1.0, 1.0, -1.0, 1.0);
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
}

void viewer_gl::on_mouse_button(GLFWwindow* window, int button, int action, int)
{
	if(button != GLFW_MOUSE_BUTTON_LEFT)
		return;

	viewer_gl* viewer = reinterpret_cast<viewer_gl*>(glfwGetWindowUserPointer(window));

	int w, h;
	double x, y;
	glfwGetWindowSize(window, &w, &h);
	glfwGetCursorPos(window, &x, &y);
	
	double norm_x = x / w;
	double norm_y = y / h;
	
	if(action == GLFW_PRESS)
	{
		if (viewer->interactive_mode) {
			viewer->handle_face_click(norm_x, norm_y);
		} else {
			viewer->vball.set_start(norm_x - 0.5, norm_y - 0.5);
		}
	} else if(action == GLFW_RELEASE && !viewer->interactive_mode) {
		viewer->vball.set_end(norm_x - 0.5, norm_y - 0.5);
	}
}

void viewer_gl::on_mouse_move(GLFWwindow* window, double x, double y)
{
	viewer_gl* viewer = reinterpret_cast<viewer_gl*>(glfwGetWindowUserPointer(window));

	if(!viewer->vball || viewer->interactive_mode)
		return;

	int w, h;
	glfwGetWindowSize(window, &w, &h);
	viewer->vball.set_middle(x / w - 0.5, y / h - 0.5);
}

void viewer_gl::on_key(GLFWwindow* window, int key, int scancode, int action, int mods)
{
	viewer_gl* viewer = reinterpret_cast<viewer_gl*>(glfwGetWindowUserPointer(window));
	
	if (action == GLFW_PRESS || action == GLFW_REPEAT) {
		viewer->ctrl_pressed = (mods & GLFW_MOD_CONTROL) != 0;
		
		if (!viewer->interactive_mode) return;
		
		face_t::face_type face;
		bool valid_key = true;
		
		switch (key) {
			case GLFW_KEY_U: face = face_t::top; break;
			case GLFW_KEY_D: face = face_t::bottom; break;
			case GLFW_KEY_F: face = face_t::front; break;
			case GLFW_KEY_B: face = face_t::back; break;
			case GLFW_KEY_L: face = face_t::left; break;
			case GLFW_KEY_R: face = face_t::right; break;
			case GLFW_KEY_SPACE: 
				viewer->solve_current_state();
				return;
			case GLFW_KEY_ESCAPE:
				glfwSetWindowShouldClose(window, GLFW_TRUE);
				return;
			case GLFW_KEY_I:
				viewer->interactive_mode = !viewer->interactive_mode;
				printf("Interactive mode %s. %s\n", 
					viewer->interactive_mode ? "enabled" : "disabled",
					viewer->interactive_mode ? "Press keys U,D,F,B,L,R to rotate faces. Hold Ctrl for counter-clockwise." : "Use mouse to rotate view.");
				return;
			default: valid_key = false; break;
		}
		
		if (valid_key) {
			int rotation_count = viewer->ctrl_pressed ? 3 : 1;
			viewer->add_rotate(face, rotation_count);
			printf("Face rotated: %c%s\n", "UDFBLR"[int(face)], viewer->ctrl_pressed ? "'" : "");
		}
	} else if (action == GLFW_RELEASE) {
		viewer->ctrl_pressed = (mods & GLFW_MOD_CONTROL) != 0;
	}
}

} // namespace __viewer_gl_impl

std::shared_ptr<viewer_t> create_opengl_viewer()
{
	return std::make_shared<__viewer_gl_impl::viewer_gl>();
}

} // namespace rubik_cube
}