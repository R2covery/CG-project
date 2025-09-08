#include "TRShaderPipeline.h"
#include <algorithm>
#include <iostream>
namespace TinyRenderer
{
	//----------------------------------------------VertexData----------------------------------------------

	TRShaderPipeline::VertexData TRShaderPipeline::VertexData::lerp(
		const TRShaderPipeline::VertexData& v0,
		const TRShaderPipeline::VertexData& v1,
		float frac)
	{
		//Linear interpolation
		VertexData result;
		result.pos = (1.0f - frac) * v0.pos + frac * v1.pos;
		result.col = (1.0f - frac) * v0.col + frac * v1.col;
		result.nor = (1.0f - frac) * v0.nor + frac * v1.nor;
		result.tex = (1.0f - frac) * v0.tex + frac * v1.tex;
		result.cpos = (1.0f - frac) * v0.cpos + frac * v1.cpos;
		result.spos.x = (1.0f - frac) * v0.spos.x + frac * v1.spos.x;
		result.spos.y = (1.0f - frac) * v0.spos.y + frac * v1.spos.y;

		return result;
	}

	TRShaderPipeline::VertexData TRShaderPipeline::VertexData::barycentricLerp(
		const VertexData& v0,
		const VertexData& v1,
		const VertexData& v2,
		glm::vec3 w)
	{
		VertexData result;
		result.pos = w.x * v0.pos + w.y * v1.pos + w.z * v2.pos;
		result.col = w.x * v0.col + w.y * v1.col + w.z * v2.col;
		result.nor = w.x * v0.nor + w.y * v1.nor + w.z * v2.nor;
		result.tex = w.x * v0.tex + w.y * v1.tex + w.z * v2.tex;
		result.cpos = w.x * v0.cpos + w.y * v1.cpos + w.z * v2.cpos;
		result.spos.x = w.x * v0.spos.x + w.y * v1.spos.x + w.z * v2.spos.x;
		result.spos.y = w.x * v0.spos.y + w.y * v1.spos.y + w.z * v2.spos.y;

		return result;
	}

	void TRShaderPipeline::VertexData::prePerspCorrection(VertexData& v)
	{
		//Perspective correction: the world space properties should be multipy by 1/w before rasterization
		//https://zhuanlan.zhihu.com/p/144331875
		//We use pos.w to store 1/w
		v.pos.w = 1.0f / v.cpos.w;
		v.pos = glm::vec4(v.pos.x * v.pos.w, v.pos.y * v.pos.w, v.pos.z * v.pos.w, v.pos.w);
		v.tex = v.tex * v.pos.w;
		v.nor = v.nor * v.pos.w;
		v.col = v.col * v.pos.w;
	}

	void TRShaderPipeline::VertexData::aftPrespCorrection(VertexData& v)
	{
		//Perspective correction: the world space properties should be multipy by w after rasterization
		//https://zhuanlan.zhihu.com/p/144331875
		//We use pos.w to store 1/w
		float w = 1.0f / v.pos.w;
		v.pos = v.pos * w;
		v.tex = v.tex * w;
		v.nor = v.nor * w;
		v.col = v.col * w;
	}

	//----------------------------------------------TRShaderPipeline----------------------------------------------

	void TRShaderPipeline::rasterize_wire(
		const VertexData& v0,
		const VertexData& v1,
		const VertexData& v2,
		const unsigned int& screen_width,
		const unsigned int& screene_height,
		std::vector<VertexData>& rasterized_points)
	{
		//Draw each line step by step
		rasterize_wire_aux(v0, v1, screen_width, screene_height, rasterized_points);
		rasterize_wire_aux(v1, v2, screen_width, screene_height, rasterized_points);
		rasterize_wire_aux(v0, v2, screen_width, screene_height, rasterized_points);
	}
	//自定义叉乘
	float cross(glm::vec2 u, glm::vec2 v);
	float cross(glm::vec2 u, glm::vec2 v) {
		return u.x * v.y - u.y * v.x;
	}
	void TRShaderPipeline::rasterize_fill_edge_function(
		const VertexData& v0,
		const VertexData& v1,
		const VertexData& v2,
		const unsigned int& screen_width,
		const unsigned int& screene_height,
		std::vector<VertexData>& rasterized_points)
	{
		int tmp = 0;
		tmp = std::min(v0.spos.x, v1.spos.x);
		tmp = std::min(tmp, v2.spos.x);
		int min_x = std::max(0, tmp);
		tmp = std::max(v0.spos.x, v1.spos.x);
		tmp = std::max(tmp, v2.spos.x);
		int max_x = std::min(static_cast<int>(screen_width) - 1, tmp);
		tmp = std::min(v0.spos.y, v1.spos.y);
		tmp = std::min(tmp, v2.spos.y);
		int min_y = std::max(0, tmp);
		tmp = std::max(v0.spos.y, v1.spos.y);
		tmp = std::max(tmp, v2.spos.y);
		int max_y = std::min(static_cast<int>(screene_height) - 1, tmp);

		glm::vec2 AB = glm::vec2(v1.spos.x - v0.spos.x, v1.spos.y - v0.spos.y);
		glm::vec2 BC = glm::vec2(v2.spos.x - v1.spos.x, v2.spos.y - v1.spos.y);
		glm::vec2 CA = glm::vec2(v0.spos.x - v2.spos.x, v0.spos.y - v2.spos.y);

		for (int x = min_x; x <= max_x; x++) {
			for (int y = min_y; y < max_y; y++) {
				glm::vec2 AP = glm::vec2(x - v0.spos.x, y - v0.spos.y);
				glm::vec2 BP = glm::vec2(x - v1.spos.x, y - v1.spos.y);
				glm::vec2 CP = glm::vec2(x - v2.spos.x, y - v2.spos.y);

				if (cross(AB, AP) <= 0 && cross(BC, BP) <= 0 && cross(CA, CP) <= 0) {
					if ((-1 * (v0.spos.x - v1.spos.x) * (v2.spos.y - v1.spos.y) + (v0.spos.y - v1.spos.y) * (v2.spos.x - v1.spos.x)) != 0 &&
						(-1 * (v1.spos.x - v2.spos.x) * (v0.spos.y - v2.spos.y) + (v1.spos.y - v2.spos.y) * (v0.spos.x - v2.spos.x)) != 0) {
						float alpha = (-1.0 * (x - v1.spos.x) * (v2.spos.y - v1.spos.y) + (y - v1.spos.y) * (v2.spos.x - v1.spos.x)) /
							(-1.0 * (v0.spos.x - v1.spos.x) * (v2.spos.y - v1.spos.y) + (v0.spos.y - v1.spos.y) * (v2.spos.x - v1.spos.x));
						float beta = (-1.0 * (x - v2.spos.x) * (v0.spos.y - v2.spos.y) + (y - v2.spos.y) * (v0.spos.x - v2.spos.x)) /
							(-1.0 * (v1.spos.x - v2.spos.x) * (v0.spos.y - v2.spos.y) + (v1.spos.y - v2.spos.y) * (v0.spos.x - v2.spos.x));
						float gamma = 1 - alpha - beta;

						VertexData dot = VertexData::barycentricLerp(v0, v1, v2, { alpha, beta, gamma });

						if (dot.spos.x < 0 || dot.spos.x >= screen_width || dot.spos.y < 0 || dot.spos.y >= screene_height) {
							continue;
						}

						dot.spos.x = x;
						dot.spos.y = y;
						rasterized_points.push_back(dot);
					}
				}
			}
		}
	}

	void TRShaderPipeline::rasterize_wire_aux(
		const VertexData& from,
		const VertexData& to,
		const unsigned int& screen_width,
		const unsigned int& screen_height,
		std::vector<VertexData>& rasterized_points)
	{
		//1: Implement Bresenham line rasterization
		// Note: You shold use VertexData::lerp(from, to, weight) for interpolation,
		//       interpolated points should be pushed back to rasterized_points.
		//       Interpolated points shold be discarded if they are outside the window.

		//       from.spos and to.spos are the screen space vertices.

		//For instance:

		// 计算水平和垂直距离
		int dx = abs(to.spos.x - from.spos.x);
		int dy = abs(to.spos.y - from.spos.y);

		// 确定步进方向
		int stepX = from.spos.x < to.spos.x ? 1 : -1;
		int stepY = from.spos.y < to.spos.y ? 1 : -1;

		// 计算增量值
		int d2x = 2 * dx;
		int d2y = 2 * dy;
		int d2y_minus_d2x = d2y - d2x;

		// 初始化当前点坐标
		int sx = from.spos.x;
		int sy = from.spos.y;

		// 将起点添加到点集合中
		rasterized_points.push_back(from);

		// 斜率小于 1 的情况
		if (dy <= dx)
		{
			// 初始化决策变量
			int flag = d2y - dx;

			// 迭代 x 坐标
			for (int i = 0; i <= dx; ++i)
			{
				// 线性插值计算当前点
				auto tmp = VertexData::lerp(from, to, static_cast<double>(i) / dx);
				// 将插值点添加到点集合中
				rasterized_points.push_back(tmp);
				// 更新当前 x 坐标
				sx += stepX;

				// 更新决策变量
				if (flag <= 0)
					flag += d2y;
				else
				{
					// 更新 y 坐标
					sy += stepY;
					flag += d2y_minus_d2x;
				}
			}
		}
		// 斜率大于 1 的情况
		else
		{
			// 初始化决策变量
			int flag = d2x - dy;

			// 迭代 y 坐标
			for (int i = 0; i <= dy; ++i)
			{
				// 线性插值计算当前点
				auto tmp = VertexData::lerp(from, to, static_cast<double>(i) / dy);
				// 将插值点添加到点集合中
				rasterized_points.push_back(tmp);
				// 更新当前 y 坐标
				sy += stepY;

				// 更新决策变量
				if (flag <= 0)
					flag += d2x;
				else
				{
					// 更新 x 坐标
					sx += stepX;
					flag -= d2y_minus_d2x;
				}
			}
		}

		// 将终点添加到点集合中
		rasterized_points.push_back(to);
	}

	void TRDefaultShaderPipeline::vertexShader(VertexData& vertex)
	{
		//Local space -> World space -> Camera space -> Project space
		vertex.pos = m_model_matrix * glm::vec4(vertex.pos.x, vertex.pos.y, vertex.pos.z, 1.0f);
		vertex.cpos = m_view_project_matrix * vertex.pos;
	}

	void TRDefaultShaderPipeline::fragmentShader(const VertexData& data, glm::vec4& fragColor)
	{
		//Just return the color.
		fragColor = glm::vec4(data.tex, 0.0, 1.0f);
	}
}