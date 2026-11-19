/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   texture_bonus.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: elsoares <elsoares@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/22 16:59:24 by sgaspar           #+#    #+#             */
/*   Updated: 2026/11/19 05:52:50 by elsoares         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../cubo_bonus.h"

static void	load_texture_direction(t_cubo *cubo, char *f, enum e_texture d)
{
	cubo->texture[d].data.img = mlx_xpm_file_to_image(cubo->mlx, f, \
&cubo->texture[d].size.x, &cubo->texture[d].size.y);
	cubo->texture[d].data.addr = mlx_get_data_addr(cubo->texture[d].data.img, \
&cubo->texture[d].data.bits_per_pixel, &cubo->texture[d].data.line_length, \
&cubo->texture[d].data.endian);
}

void	load_texture_data(t_cubo *cubo)
{
	load_texture_direction(cubo, cubo->maps->no, e_N);
	load_texture_direction(cubo, cubo->maps->so, e_S);
	load_texture_direction(cubo, cubo->maps->ea, e_E);
	load_texture_direction(cubo, cubo->maps->we, e_W);
	if (cubo->maps->ceiling_texture)
		load_texture_direction(cubo, cubo->maps->ceiling_texture, e_CEILING);
	if (cubo->maps->floor_texture)
		load_texture_direction(cubo, cubo->maps->floor_texture, e_FLOOR);
}
