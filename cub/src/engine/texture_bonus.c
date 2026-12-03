/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   texture_bonus.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: elsoares <elsoares@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/22 19:22:01 by sgaspar           #+#    #+#             */
/*   Updated: 2026/11/19 05:54:50 by elsoares         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../cubo_bonus.h"

static enum e_texture	get_dir(t_cubo *cubo)
{
	enum e_texture	surf;

	if (cubo->side == 0 && cubo->ray_dir.x > 0)
		surf = e_E;
	if (cubo->side == 0 && cubo->ray_dir.x < 0)
		surf = e_W;
	if (cubo->side == 1 && cubo->ray_dir.y > 0)
		surf = e_S;
	if (cubo->side == 1 && cubo->ray_dir.y < 0)
		surf = e_N;
	return (surf);
}

static int	get_tex_x(t_cubo *cubo)
{
	double	wall_x;
	int		tex_x;

	if (cubo->side == 0)
		wall_x = cubo->player.y + cubo->perp_wall_dist * cubo->ray_dir.y;
	else
		wall_x = cubo->player.x + cubo->perp_wall_dist * cubo->ray_dir.x;
	wall_x -= floor((wall_x));
	tex_x = (int)(wall_x * (double)(cubo->texture[get_dir(cubo)].size.x));
	if (cubo->side == 0 && cubo->ray_dir.x > 0)
		tex_x = cubo->texture[e_E].size.x - tex_x - 1;
	if (cubo->side == 0 && cubo->ray_dir.x < 0)
		tex_x = cubo->texture[e_W].size.x - tex_x - 1;
	if (cubo->side == 1 && cubo->ray_dir.y > 0)
		tex_x = cubo->texture[e_S].size.x - tex_x - 1;
	if (cubo->side == 1 && cubo->ray_dir.y < 0)
		tex_x = cubo->texture[e_N].size.x - tex_x - 1;
	return (tex_x);
}

double	get_fog_brightness(double distance)
{
	double	t;
	double	fog;
	double	brightness;

	if (distance <= FOG_START)
		return (1.0);
	t = (distance - FOG_START) / (FOG_END - FOG_START);
	if (t > 1.0)
		t = 1.0;
	fog = t * t * (3.0 - 2.0 * t);
	brightness = 1.0 - FOG_STRENGTH * fog;
	if (brightness < 0.0)
		brightness = 0.0;
	if (brightness > 1.0)
		brightness = 1.0;
	return (brightness);
}

int	apply_fog(int color, double brightness)
{
	int	red;
	int	green;
	int	blue;

	red = ((color >> 16) & 0xFF) * brightness;
	green = ((color >> 8) & 0xFF) * brightness;
	blue = (color & 0xFF) * brightness;
	return ((red << 16) | (green << 8) | blue);
}

static void	draw_lines(t_cubo *cubo, struct s_point p, int line_h, int x)
{
	double	step;
	double	tex_pos;
	double	brightness;
	int		color;
	int		y;
	int		tex_y;

	brightness = get_fog_brightness(cubo->perp_wall_dist);
	step = 1.0 * cubo->texture[get_dir(cubo)].size.y / line_h;
	tex_pos = (p.start - PITCH - S_HEIGHT / 2.0 + line_h / 2.0) * step;
	y = p.start - 1;
	while (++y < p.end)
	{
		tex_y = (int)tex_pos & (cubo->texture[get_dir(cubo)].size.y - 1);
		tex_pos += step;
		color = ft_mlx_pixel_get(&cubo->texture[get_dir(cubo)].data, \
get_tex_x(cubo), tex_y);
		if (cubo->side == 1)
			color = (color >> 1) & 8355711;
		color = apply_fog(color, brightness);
		ft_mlx_pixel_put(&cubo->canva, x, y, color);
	}
}

static int	get_plane_tex(double position, int texture_size)
{
	int	tex;

	tex = (int)((position - floor(position)) * texture_size);
	if (tex < 0)
		tex = 0;
	if (tex >= texture_size)
		tex = texture_size - 1;
	return (tex);
}

static int	get_sky_tex_x(t_cubo *cubo, int x)
{
	double	camera_x;
	double	ray_x;
	double	ray_y;
	double	angle;

	camera_x = 2 * x / (double)S_WIDTH - 1;
	ray_x = cubo->dir.x + cubo->plane.x * camera_x;
	ray_y = cubo->dir.y + cubo->plane.y * camera_x;
	angle = atan2(ray_y, ray_x) + 3.14159265358979323846;
	return ((int)(angle / (2.0 * 3.14159265358979323846)
			* cubo->texture[e_CEILING].size.x)
		% cubo->texture[e_CEILING].size.x);
}

static int	get_sky_tex_y(t_cubo *cubo, int y)
{
	double	focal_length;
	double	elevation;
	int		tex_y;

	focal_length = S_WIDTH / (2.0 * hypot(cubo->plane.x, cubo->plane.y));
	elevation = atan((S_HEIGHT / 2.0 + PITCH - y) / focal_length);
	tex_y = (int)((0.5 - elevation / 3.14159265358979323846)
			* cubo->texture[e_CEILING].size.y);
	if (tex_y < 0)
		tex_y = 0;
	if (tex_y >= cubo->texture[e_CEILING].size.y)
		tex_y = cubo->texture[e_CEILING].size.y - 1;
	return (tex_y);
}

static void	draw_plane_row(t_cubo *cubo, int y, t_2d_f ray_left,
	t_2d_f ray_right, int *sky_tex_x)
{
	double	row_distance;
	t_2d_f	floor_step;
	t_2d_f	floor_position;
	int		x;
	int		tex_x;
	int		tex_y;
	int		color;
	double	row_offset;
	int		sky_tex_y;
	double	brightness;

	row_offset = fabs((double)y - (S_HEIGHT / 2.0 + PITCH));
	if (row_offset < 1.0)
		row_offset = 1.0;
	row_distance = (S_HEIGHT / 2.0) / row_offset;
	brightness = 1.0;
	if (y >= S_HEIGHT / 2 + PITCH)
		brightness = get_fog_brightness(row_distance);
	floor_step.x = row_distance * (ray_right.x - ray_left.x) / S_WIDTH;
	floor_step.y = row_distance * (ray_right.y - ray_left.y) / S_WIDTH;
	floor_position.x = cubo->player.x + row_distance * ray_left.x;
	floor_position.y = cubo->player.y + row_distance * ray_left.y;
	sky_tex_y = 0;
	if (y < S_HEIGHT / 2 + PITCH && cubo->texture[e_CEILING].data.img)
		sky_tex_y = get_sky_tex_y(cubo, y);
	x = -1;
	while (++x < S_WIDTH)
	{
		if (y < S_HEIGHT / 2 + PITCH
			&& cubo->texture[e_CEILING].data.img)
		{
			tex_x = sky_tex_x[x];
			tex_y = sky_tex_y;
			color = ft_mlx_pixel_get(&cubo->texture[e_CEILING].data,
					tex_x, tex_y);
		}
		else if (y >= S_HEIGHT / 2 + PITCH
			&& cubo->texture[e_FLOOR].data.img)
		{
			tex_x = get_plane_tex(floor_position.x,
					cubo->texture[e_FLOOR].size.x);
			tex_y = get_plane_tex(floor_position.y,
					cubo->texture[e_FLOOR].size.y);
			color = ft_mlx_pixel_get(&cubo->texture[e_FLOOR].data,
					tex_x, tex_y);
		}
		else if (y < S_HEIGHT / 2 + PITCH)
			color = create_trgb(1, cubo->maps->ceiling);
		else
			color = create_trgb(1, cubo->maps->floor);
		if (y >= S_HEIGHT / 2 + PITCH)
			color = apply_fog(color, brightness);
		ft_mlx_pixel_put(&cubo->canva, x, y, color);
		floor_position.x += floor_step.x;
		floor_position.y += floor_step.y;
	}
}

void	draw_planes(t_cubo *cubo)
{
	t_2d_f	ray_left;
	t_2d_f	ray_right;
	int		sky_tex_x[S_WIDTH];
	int		x;
	int		y;

	ray_left.x = cubo->dir.x - cubo->plane.x;
	ray_left.y = cubo->dir.y - cubo->plane.y;
	ray_right.x = cubo->dir.x + cubo->plane.x;
	ray_right.y = cubo->dir.y + cubo->plane.y;
	if (cubo->texture[e_CEILING].data.img)
	{
		x = -1;
		while (++x < S_WIDTH)
			sky_tex_x[x] = get_sky_tex_x(cubo, x);
	}
	y = -1;
	while (++y < S_HEIGHT)
		draw_plane_row(cubo, y, ray_left, ray_right, sky_tex_x);
}

void	draw_to_canva(t_cubo *cubo, int x)
{
	double	wall_x;
	int		line_h;
	int		start;
	int		end;

	line_h = (int)(S_HEIGHT / cubo->perp_wall_dist);
	start = -line_h / 2 + S_HEIGHT / 2 + PITCH;
	end = line_h / 2 + S_HEIGHT / 2 + PITCH;
	if (start < 0)
		start = 0;
	if (end >= S_HEIGHT)
		end = S_HEIGHT - 1;
	if (cubo->side == 0)
		wall_x = cubo->player.y + cubo->perp_wall_dist * cubo->ray_dir.y;
	else
		wall_x = cubo->player.x + cubo->perp_wall_dist * cubo->ray_dir.x;
	wall_x -= floor((wall_x));
	draw_lines(cubo, (struct s_point){start, end}, line_h, x);
}
