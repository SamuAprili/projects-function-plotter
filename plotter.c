#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <math.h>
#include <float.h>
#include <SDL2/SDL.h>

#include "tinyexpr.h"

#define WIDTH 900
#define HEIGHT 600

#define GRAY 0x252525
#define WHITE 0xFFFFFF


// array that memorizes the key state
typedef struct {
	int input[256];
} App;

App app;

// scale variable: can be setted as the second input, to zoom in the function 
double scale = 1;


/* 
 * Updates the key state, according to the input event, during the event loop
 */
void handle_input(SDL_Event* event);



/*
 * Draws a SDL_Rect in the surface givent its screen coordinates in grid coordinates (the center of the grid is (WIDTH/2, HEIGHT/2))
 */
void get_grid_coordinate(SDL_Surface* surface, SDL_Rect* rect, Uint32 color) {
	// gets the centers
	int x_center = surface->w / 2;
	int y_center = surface->h / 2;
		

	int x_grid = x_center + rect->x;
	int y_grid = y_center - rect->y;

	SDL_Rect shifted_rect = (SDL_Rect){x_grid, y_grid, rect->w, rect->h};
	SDL_FillRect(surface, &shifted_rect, color);
}

/*
 * Draws on the given 'surface' the x and y axis
 */
void draw_grid(SDL_Surface* surface) {
	// y 
	SDL_Rect y = (SDL_Rect){surface->w / 2, 0, 1, surface->h};

	SDL_FillRect(surface, &y, GRAY);
	
	// x
	SDL_Rect x = (SDL_Rect){0, surface->h / 2, surface->w, 1};

	SDL_FillRect(surface, &x, GRAY);
} 

/*
 * Draws a one dimensional function, given the input argument.
 */
void draw_1d_function(SDL_Surface* surface, char* function) {
	double x;
	te_variable var[] = {{"x", &x}};
	
	// set up the array that contains the x axis value 
	double d_sampling = 1 / scale;
	double max_value = (surface->w / 2.0) * d_sampling;
	int x_len = surface->w;
	double x_axis[x_len];
	for (int i = 0; i < x_len; i++) {
		x_axis[i] = ((double)i * d_sampling) - max_value;
	}

	// set up the expr and the result array
	int err;
	te_expr* expr = te_compile(function, var, 1, &err);
	double res[x_len];

	// computes the result for each x value
	for (int i = 0; i < x_len; i++) {
		x = x_axis[i];
		res[i] = te_eval(expr);
	}

	// draws every result as dots in the surface, at grid coords
	SDL_Rect dot = (SDL_Rect){0, 0, 1, 1};
	for (int i = 0; i < x_len; i++) {
		dot.x = (int)(x_axis[i] * scale);
		dot.y = (int)round(res[i] * scale);
		get_grid_coordinate(surface, &dot, WHITE);
	}

	te_free(expr);
	
}

/*
 * Computes the index on a linear array given the matrix indices (i,j)
 */ 
int get_index(int i, int j, int x_len) {
	return (j * x_len + i);
}

/* 
 * Draws a two variables function, given the input argument: it first computes the x and y axis, filled with values based on the scale, then it computes
 * the result matrix, and converts its values in red-scale value (Uint8), from 0 to 255; at the end it updates the surface with the pre-calculated values.
 */
void draw_2d_function(SDL_Surface* surface, char* function) {
	double x, y;
	te_variable var[] = {{"x", &x}, {"y", &y}};
	
	// set up the arrays that contain the x axis value and the y axis value
	double d_sampling = 1 / scale;
	double max_value_x = (surface->w / 2.0) * d_sampling;
	double max_value_y = (surface->h / 2.0) * d_sampling;
	int x_len = surface->w;
	int y_len = surface->h;
	double x_axis[x_len];
	double y_axis[y_len];
	for (int i = 0; i < x_len; i++) {
		x_axis[i] = ((double)i * d_sampling) - max_value_x;
	}
	for (int i = 0; i < y_len; i++) {
		y_axis[i] = ((double)i * d_sampling) - max_value_y;
	}
	
	// set up the expr and the result 2 dimensional array
	int err;

	te_expr* expr = te_compile(function, var, 2, &err);
	int total_len = x_len * y_len;
	double* res = (double*)malloc(sizeof(double) * total_len);

	// computes the result for each (x,y) pair
	for (int i = 0; i < x_len; i++) {
		for (int j = 0; j < y_len; j++) {
			x = x_axis[i];
			y = y_axis[j];
			res[get_index(i,j,x_len)] = te_eval(expr);
		}
	}

	// normalizes all the values in the 0:1 range: we need to find the minimum value in the matrix and the maximum; 
	// searches the max and min value
	double max = -DBL_MAX;
	double min = DBL_MAX;
	for (int i = 0; i < x_len; i++) {
		for (int j = 0; j < y_len; j++) {
			if (res[get_index(i,j,x_len)] > max) max = res[get_index(i,j,x_len)];
			if (res[get_index(i,j,x_len)] < min) min = res[get_index(i,j,x_len)];
		}
	}
	
	// normalization
	double range = max - min;
	if (range == 0.0) range = 1.0;
	for (int i = 0; i < x_len; i++) {
		for (int j = 0; j < y_len; j++) {
			res[get_index(i,j,x_len)] = (res[get_index(i,j,x_len)] - min) / range;
		}
	}	
	
	// locks the surface, in order to write in it
	SDL_LockSurface(surface);

	// gets the actual pixel adress
	Uint32* pixels = (Uint32*)surface->pixels;
	int pitch_pixels = surface->pitch / sizeof(Uint32);
	
	for (int i = 0; i < x_len; i++) {
		for (int j = 0; j < y_len; j++) {
			Uint8 color = (res[get_index(i,j,x_len)] * 255.0);
			// draws directly on the pixel (i,j)
			pixels[(j * pitch_pixels) + i] = SDL_MapRGB(surface->format, color, 0, 0);
			
		}
	}

	SDL_UnlockSurface(surface);

	te_free(expr);
	free(res);
}

int main(int argc, char* argv[]) {
	if (argc == 3) {
		// gets the number of variables of the function
		int var = atoi(argv[2]);
		if (var != 1 && var != 2) {
			fprintf(stderr, "Incorrect variables value: Usage: %s %s <num_of_variables(1 or 2)>\n", argv[0], argv[1]);
			return -1;
		}

		// Validation of the mathematical expression 
		int err;
		double x_dum, y_dum;
		te_variable vars[] = {{"x", &x_dum}, {"y", &y_dum}};
		te_expr* expr_dum = te_compile(argv[1], vars, var, &err);
		if (expr_dum == NULL) {
			fprintf(stderr, "Incorrect expression: error at position %d\n", err);
			return -1;
		}
		te_free(expr_dum);
		
		// initializes the sdl subsystem
		if (SDL_InitSubSystem(SDL_INIT_VIDEO) < 0) {
			fprintf(stderr, "Error occured during SDL subsystem initialization\n");
			return -1;
		}
		
		
		// set up the window and the surface
		SDL_Window* window = SDL_CreateWindow("Mathematical function", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WIDTH, HEIGHT, SDL_WINDOW_ALLOW_HIGHDPI | SDL_WINDOW_RESIZABLE);
		if (window == NULL) {
			fprintf(stderr, "Error occured during window creation\n");
			SDL_DestroyWindow(window);
			return -1;
		}

		SDL_Surface* surface = SDL_GetWindowSurface(window);
		if (surface == NULL) {
			fprintf(stderr, "Error occured during surface creation\n");
			SDL_DestroyWindow(window);
			return -1;
		}

		
		draw_grid(surface);
		
		(var == 1) ? draw_1d_function(surface, argv[1]) : draw_2d_function(surface, argv[1]);

		SDL_UpdateWindowSurface(window);
		// rendering loop
		bool is_running = true;
		while (is_running) {
			bool needs_redraw = false;
			SDL_Event event;
			while (SDL_PollEvent(&event)) {
				// quit event
				if (event.type == SDL_QUIT) {
					is_running = false;
				}

				// resizing events
				else if (event.type == SDL_WINDOWEVENT) {
					surface = SDL_GetWindowSurface(window);
					if (surface == NULL) {
						fprintf(stderr, "Error occured in re-getting the surface\n");
						SDL_DestroyWindow(window);
						return -1;
					}

					needs_redraw = true;
				}
				
				// updates key state
				handle_input(&event);
			}

			// check if any key input event occured
			if (app.input[SDL_SCANCODE_W]) {
				scale *= 1.05; 
				needs_redraw = true;
			}
			if (app.input[SDL_SCANCODE_S]) {
				if (scale > 0.05) {
					scale /= 1.05;		
					needs_redraw = true;
				}
			}

			// redraw the surface if necessary
			if (needs_redraw) {
				SDL_FillRect(surface, NULL, SDL_MapRGB(surface->format, 0, 0, 0));
				draw_grid(surface);
				(var == 1) ? draw_1d_function(surface, argv[1]) : draw_2d_function(surface, argv[1]);
				SDL_UpdateWindowSurface(window);
			}
			
			SDL_Delay(20);
		}

		
		SDL_DestroyWindow(window);
		SDL_QuitSubSystem(SDL_INIT_VIDEO);
		return 0;
	}

	else {
		fprintf(stderr, "Usage: %s <\"expression\"> <num_of_variables(1 or 2)>\n", argv[0]);
		return -1;
	}
}

void handle_input(SDL_Event* event) {
	if (event->type == SDL_KEYDOWN) {
		app.input[event->key.keysym.scancode] = true;
		
	}
	if (event->type == SDL_KEYUP) {
		app.input[event->key.keysym.scancode] = false;
	}
}
