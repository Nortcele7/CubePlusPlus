#ifndef __VIEWER_H__
#define __VIEWER_H__

#include "cube.h"
#include "cube4.h"
// #include "cube4.h"
#include <memory>
//	virtual void set_cube(const cube4_t&) = 0;
namespace rubik_cube
{
class viewer_t
{
public:
	virtual ~viewer_t() = default;
public:
	virtual void run() = 0;
	virtual bool init(int&, char**&) = 0;
	virtual void set_cube(const cube_t&) = 0;
	virtual void set_cube(const cube4_t&) = 0;
	virtual void set_rotate_duration(double second) = 0;
	virtual void add_rotate(face_t::face_type, int) = 0;
	virtual void add_rotate(face_t::face_type, int, int) = 0;
	virtual void set_interactive_mode(bool enabled) = 0;
	virtual void set_algorithm(std::shared_ptr<algo_t> algorithm) = 0;
	virtual void solve_current_state() = 0;
};

std::shared_ptr<viewer_t> create_opengl_viewer();
}

#endif // __VIEWER_H__
