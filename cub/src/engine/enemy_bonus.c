/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   enemy_bonus.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: elsoares <elsoares@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/28 13:54:03 by elsoares          #+#    #+#             */
/*   Updated: 2026/11/28 13:54:03 by elsoares         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "engine_bonus.h"

typedef struct s_enemy_projection
{
	double	depth;
	int		start_x;
	int		end_x;
	int		start_y;
	int		end_y;
	int		width;
	int		height;
	double	brightness;
}	t_enemy_projection;

typedef struct s_enemy_column
{
	int	screen_x;
	int	texture_x;
	int	start_y;
	int	end_y;
}	t_enemy_column;

static char	*g_enemy_frame_paths[ENEMY_FRAME_COUNT] = {
	"./textures_xpm/Enemy/Heian-Era_Two-Faced Sukuna Sprite.xpm",
	"./textures_xpm/Enemy/Frame1_Left_contact.xpm",
	"./textures_xpm/Enemy/Frame2_Passing_pose.xpm",
	"./textures_xpm/Enemy/Frame3_Right_contact.xpm",
	"./textures_xpm/Enemy/Frame4_Passing_pose.xpm",
	"./textures_xpm/Enemy/Frame5_Left_contact.xpm",
	"./textures_xpm/Enemy/Frame6_Final_transition.xpm"
};

static void	find_enemy_position(t_cubo *cubo)
{
	int	x;
	int	y;

	y = 0;
	while (y < cubo->maps->height)
	{
		x = 0;
		while (cubo->maps->grid[y][x] && cubo->maps->grid[y][x] != '\n')
		{
			if (cubo->maps->grid[y][x] == 'M')
			{
				cubo->enemy.position = (t_2d_f){x + 0.5, y + 0.5};
				cubo->enemy.active = true;
				cubo->maps->grid[y][x] = '0';
				return ;
			}
			x++;
		}
		y++;
	}
}

static int	load_enemy_frame(t_cubo *cubo, int index)
{
	t_text2d	*frame;

	frame = &cubo->enemy.frames[index];
	frame->data.img = mlx_xpm_file_to_image(cubo->mlx,
			g_enemy_frame_paths[index], &frame->size.x, &frame->size.y);
	if (!frame->data.img)
		return (print_error("Error\nCould not load enemy frame\n"), 1);
	frame->data.addr = mlx_get_data_addr(frame->data.img,
			&frame->data.bits_per_pixel, &frame->data.line_length,
			&frame->data.endian);
	if (!frame->data.addr)
		return (print_error("Error\nCould not read enemy frame\n"), 1);
	return (0);
}

int	init_enemy(t_cubo *cubo)
{
	int	index;

	find_enemy_position(cubo);
	if (!cubo->enemy.active)
		return (0);
	index = 0;
	while (index < ENEMY_FRAME_COUNT)
	{
		if (load_enemy_frame(cubo, index))
			return (1);
		index++;
	}
	return (0);
}

void	update_enemy(t_cubo *cubo)
{
	if (!cubo->enemy.active || cubo->frame_time <= 0.0
		|| cubo->frame_time > 0.25)
		return ;
	cubo->enemy.animation_time += cubo->frame_time;
	while (cubo->enemy.animation_time >= ENEMY_FRAME_TIME)
	{
		cubo->enemy.animation_time -= ENEMY_FRAME_TIME;
		cubo->enemy.current_frame++;
		if (cubo->enemy.current_frame == ENEMY_FRAME_COUNT)
			cubo->enemy.current_frame = 0;
	}
}

static t_2d_f	get_enemy_transform(t_cubo *cubo)
{
	t_2d_f	relative;
	double	determinant;

	relative.x = cubo->enemy.position.x - cubo->player.x;
	relative.y = cubo->enemy.position.y - cubo->player.y;
	determinant = cubo->plane.x * cubo->dir.y
		- cubo->dir.x * cubo->plane.y;
	return ((t_2d_f){
		(cubo->dir.y * relative.x - cubo->dir.x * relative.y) / determinant,
		(-cubo->plane.y * relative.x + cubo->plane.x * relative.y)
		/ determinant});
}

static bool	set_enemy_size(t_cubo *cubo, t_enemy_projection *projection)
{
	t_text2d	*frame;

	frame = &cubo->enemy.frames[cubo->enemy.current_frame];
	if (frame->size.y <= 0)
		return (false);
	projection->height = (int)(S_HEIGHT / projection->depth);
	projection->width = (int)(projection->height * frame->size.x
			/ (double)frame->size.y);
	return (projection->height > 0 && projection->width > 0);
}

static bool	project_enemy(t_cubo *cubo, t_enemy_projection *projection)
{
	t_2d_f	transform;
	double	screen_x;

	transform = get_enemy_transform(cubo);
	if (transform.y <= 0.1)
		return (false);
	projection->depth = transform.y;
	projection->brightness = get_fog_brightness(projection->depth);
	if (!set_enemy_size(cubo, projection))
		return (false);
	screen_x = S_WIDTH / 2.0 * (1.0 + transform.x / transform.y);
	if (screen_x + projection->width / 2.0 < 0
		|| screen_x - projection->width / 2.0 >= S_WIDTH)
		return (false);
	projection->start_x = (int)screen_x - projection->width / 2;
	projection->end_x = projection->start_x + projection->width;
	projection->start_y = S_HEIGHT / 2 + PITCH - projection->height / 2;
	projection->end_y = projection->start_y + projection->height;
	return (true);
}

static void	draw_enemy_column(t_cubo *cubo, t_enemy_projection *projection,
	t_text2d *frame, t_enemy_column *column)
{
	int	texture_y;
	int	y;
	int	color;

	if (projection->depth >= cubo->zbuffer[column->screen_x])
		return ;
	y = column->start_y;
	while (y < column->end_y)
	{
		texture_y = (y - projection->start_y) * frame->size.y
			/ projection->height;
		color = ft_mlx_pixel_get(&frame->data, column->texture_x, texture_y);
		if ((unsigned int)color != 0xFF000000U)
		{
			color = apply_fog(color, projection->brightness);
			ft_mlx_pixel_put(&cubo->canva, column->screen_x, y, color);
		}
		y++;
	}
}

void	draw_enemy(t_cubo *cubo)
{
	t_enemy_projection	projection;
	t_enemy_column		column;
	t_text2d			*frame;
	int					start_x;
	int					x;

	if (!cubo->enemy.active || !project_enemy(cubo, &projection))
		return ;
	frame = &cubo->enemy.frames[cubo->enemy.current_frame];
	start_x = projection.start_x;
	if (start_x < 0)
		start_x = 0;
	if (projection.end_x > S_WIDTH)
		projection.end_x = S_WIDTH;
	x = start_x;
	while (x < projection.end_x)
	{
		column.screen_x = x;
		column.texture_x = (x - projection.start_x) * frame->size.x
			/ projection.width;
		column.start_y = projection.start_y;
		column.end_y = projection.end_y;
		if (column.start_y < 0)
			column.start_y = 0;
		if (column.end_y > S_HEIGHT)
			column.end_y = S_HEIGHT;
		draw_enemy_column(cubo, &projection, frame, &column);
		x++;
	}
}
