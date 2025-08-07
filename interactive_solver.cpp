#include "viewer.h"
#include "algo.h"
#include <random>
#include <cstdio>
#include <fstream>
#include <map>
#include <string>
#include <iostream>
#include <sstream>
using namespace rubik_cube;

std::random_device rd;
std::mt19937 mt(rd());
const char* data_file = "krof.dat";
const char* face_str = "UDFBLR";

bool is_file_exist(const char* filename)
{
	std::ifstream ifs(filename);
	return ifs.good();
}

void put_rotate(int c1, int c2)
{
	std::putchar(face_str[c1]);
	if(c2 > 1) std::putchar(c2 == 2 ? '2' : '\'');
}

face_t::face_type parse_face(char c)
{
	switch(c)
	{
		case 'U': return face_t::top;
		case 'D': return face_t::bottom;
		case 'F': return face_t::front;
		case 'B': return face_t::back;
		case 'L': return face_t::left;
		case 'R': return face_t::right;
		default: return face_t::top; // default fallback
	}
}

int parse_count(const std::string& move_str, int face_pos)
{
	if(face_pos + 1 < move_str.length())
	{
		if(move_str[face_pos + 1] == '2') return 2;
		if(move_str[face_pos + 1] == '\'') return 3; // counter-clockwise is 3 rotations
	}
	return 1; // default clockwise
}

move_seq_t parse_moves(const std::string& input)
{
	move_seq_t moves;
	std::stringstream ss(input);
	std::string move;
	
	while(ss >> move)
	{
		if(move.empty()) continue;
		
		face_t::face_type face = parse_face(move[0]);
		int count = parse_count(move, 0);
		moves.push_back(std::make_pair(face, count));
	}
	
	return moves;
}

void apply_moves_to_cube(cube_t& cube, const move_seq_t& moves)
{
	for(const auto& move : moves)
	{
		cube.rotate(move.first, move.second);
	}
}

void output_usage(std::string str = "")
{
	if(!str.empty())
		std::printf("Error: %s\n", str.c_str());
	std::puts("Usage: ./interactive_solver -tra");
	std::puts("-t maximum thread used to calculate [default: 1].");
	std::puts("-r random rotation times to generate a cube (ignored in manual mode).");
	std::puts("-a which algorithm to be used to solve the cube.");
	std::puts("   only two algorithms available: krof, kociemba.");
	std::puts("   [default: kociemba]");
	std::puts("-m manual mode: enter your own scramble sequence");
	std::puts("-i interactive mode: use keyboard to input moves live");
	std::exit(0);
}

int main(int argc, char** argv)
{
	std::map<std::string, std::string> M;
	bool manual_mode = false;
	bool interactive_mode = false;
	
	for(int i = 1; i != argc; ++i)
	{
		if(argv[i][0] == '-')
		{
			std::string key = argv[i] + 1;
			if(key == "m")
			{
				manual_mode = true;
				continue;
			}
			if(key == "i")
			{
				interactive_mode = true;
				continue;
			}
			if(key != "t" && key != "r" && key != "a")
				output_usage();

			if(i + 1 >= argc) output_usage();
			M[key] = argv[++i];
		}
	}

	std::string algo_type = "kociemba";

	if(M.count("a"))
	{
		if(M["a"] != "kociemba" && M["a"] != "krof")
			output_usage();
		algo_type = M["a"];
	}

	int random_times = algo_type == "krof" ? 15 : 200;

	if(M.count("r"))
	{
		random_times = std::atoi(M["r"].c_str());
		if(random_times < 0)
			output_usage("random times cannot be negative!");
	}

	int thread_num = 4;
	if(M.count("t"))
	{
		thread_num = std::atoi(M["t"].c_str());
		if(thread_num < 0)
			output_usage("thread number cannot be negative!");
		else if(thread_num > 32)
			output_usage("thread number is too large!");
	}

	auto viewer = create_opengl_viewer();

	std::shared_ptr<algo_t> algo;
	if(algo_type == "krof")
	{
		algo = create_krof_algo(thread_num);

		if(is_file_exist(data_file))
		{
			std::puts("Reading data file...");
			algo->init(data_file);
		} else {
			std::puts("Initializing heuristic function table...");
			algo->init();
			algo->save("krof.dat");  
		}
	} else {
		algo = create_kociemba_algo(thread_num);

		std::puts("Initializing heuristic function table...");
		algo->init();
	}

	cube_t c;
	move_seq_t scramble_moves;

	if(manual_mode)
	{
		std::cout << "Manual Mode - Enter your scramble sequence." << std::endl;
		std::cout << "Use standard notation: U, D, F, B, L, R" << std::endl;
		std::cout << "Add ' for counter-clockwise (e.g., U') or 2 for double turns (e.g., U2)" << std::endl;
		std::cout << "Example: R U R' U' R' F R2 U' R' U' R U R' F'" << std::endl;
		std::cout << "Enter scramble (or press Enter for solved cube): ";
		
		std::string input;
		std::getline(std::cin, input);
		
		if(!input.empty())
		{
			scramble_moves = parse_moves(input);
			std::cout << "Applied scramble: ";
			for(const auto& move : scramble_moves)
			{
				put_rotate(int(move.first), move.second);
				std::cout << " ";
			}
			std::cout << std::endl;
		}
		else
		{
			std::cout << "Using solved cube." << std::endl;
		}
		
		// Apply scramble to cube
		c = cube_t(); // Start with solved cube
		apply_moves_to_cube(c, scramble_moves);

		std::puts("Calculating optimal solution...");
		move_seq_t ans = algo->solve(c);
		
		viewer->init(argc, argv);
		viewer->set_rotate_duration(1.0);
		viewer->set_cube(c);
		
		std::cout << "Solution: ";
		for(auto x : ans)
		{
			put_rotate(int(x.first), (x.second % 4 + 4) & 3);
			std::cout << " ";
			viewer->add_rotate(x.first, x.second);
		}
		std::printf("\nSolution needs %d steps.", (int)ans.size());
		std::fflush(stdout);
		viewer->run();
	}
	else if(interactive_mode)
	{
		std::cout << "Interactive Mode - Use keyboard to input moves!" << std::endl;
		std::cout << "Controls:" << std::endl;
		std::cout << "- Press U,D,F,B,L,R keys to rotate faces" << std::endl;
		std::cout << "- Hold Ctrl + key for counter-clockwise rotation" << std::endl;
		std::cout << "- Press SPACE to solve the current cube state" << std::endl;
		std::cout << "- Press ESC to exit" << std::endl;
		std::cout << "- Press I to toggle interactive mode on/off" << std::endl;
		std::cout << "\nStarting with solved cube. Make your moves!" << std::endl;
		
		// Start with solved cube
		c = cube_t();
		
		viewer->init(argc, argv);
		viewer->set_rotate_duration(0.5); // Faster animations for interactive use
		viewer->set_cube(c);
		viewer->set_interactive_mode(true);
		viewer->set_algorithm(algo);
		viewer->run(); // This will handle all the keyboard input and solving
	}
	else
	{
		std::uniform_int_distribution<int> gen(0, 5);
		std::uniform_int_distribution<int> gen2(1, 3);

		std::puts("Generating random cube...");
		for(int i = 0; i != random_times; ++i)
		{
			int c1 = gen(mt), c2 = gen2(mt);
			scramble_moves.push_back(std::make_pair(face_t::face_type(c1), c2));
			put_rotate(c1, c2);
		}
		std::cout << std::endl;
		
		// Apply scramble to cube
		c = cube_t(); // Start with solved cube
		apply_moves_to_cube(c, scramble_moves);

		std::puts("Calculating optimal solution...");
		move_seq_t ans = algo->solve(c);
		std::puts("");

		viewer->init(argc, argv);
		viewer->set_rotate_duration(1.0);
		viewer->set_cube(c);
		
		std::cout << "Solution: ";
		for(auto x : ans)
		{
			put_rotate(int(x.first), (x.second % 4 + 4) & 3);
			std::cout << " ";
			viewer->add_rotate(x.first, x.second);
		}

		std::printf("\nSolution needs %d steps.", (int)ans.size());
		std::fflush(stdout);
		viewer->run();
	}
	
	return 0;
}
