#include "bvh.h"

#include <algorithm>
#include <numeric>

int bvh::build(const int start, const int end) {
	const int node_index = static_cast<int>(nodes.size());
	nodes.emplace_back();

	constexpr double inf = std::numeric_limits<double>::infinity();

	aabb bounds(
		point3(inf, inf, inf),
		point3(-inf, -inf, -inf)
	);

	aabb centroid_bounds(
		point3(inf, inf, inf),
		point3(-inf, -inf, -inf)
	);

	for (int i = start; i < end; i++) {
		const triangle& tri = *tris[indices[i]];

		bounds.expand(tri.get_bounds());
		centroid_bounds.expand(tri.get_centroid());
	}

	const int count = end - start;

	if (count <= 4) {
		nodes[node_index].bounds = bounds;
		nodes[node_index].start = start;
		nodes[node_index].count = count;

		return node_index;
	}

	const int axis = centroid_bounds.longest_axis();
	const int mid = start + count / 2;

	std::nth_element(
		indices.begin() + start,
		indices.begin() + mid,
		indices.begin() + end,
		[&](int a, int b) {
			return tris[a]->get_centroid()[axis] < tris[b]->get_centroid()[axis];
		}
	);

	const int left = build(start, mid), right = build(mid, end);

	nodes[node_index].bounds = bounds;
	nodes[node_index].left = left;
	nodes[node_index].right = right;

	return node_index;
}

bvh::bvh(const std::vector<std::shared_ptr<triangle>>& triangles) : tris(triangles) {
	indices.resize(tris.size());
	std::iota(indices.begin(), indices.end(), 0);

	if (!indices.empty()) build(0, static_cast<int>(indices.size()));
}

const hit_record bvh::intersect(const ray& r) {
	if (nodes.empty()) return hit_record();

	return intersect_node(0, r);
}

const hit_record bvh::intersect_node(const int index, const ray& r) {
	node& n = nodes[index];

	if (!n.bounds.intersect(r)) return hit_record();

	if (n.is_leaf()) {
		primitive* closest = nullptr;
		double closest_t = std::numeric_limits<double>::infinity();
		 
		for (int i = n.start; i < n.start + n.count; i++) {
			const std::shared_ptr<triangle>& tri = tris[indices[i]];
			const hit_record hit = tri->intersect(r);

			if (hit.valid && hit.t > 0.001 && hit.t < closest_t) {
				closest_t = hit.t;
				closest = tri.get();
			}
		}

		return closest == nullptr ? hit_record() : hit_record(closest_t, closest);
	}

	node& left = nodes[n.left];
	node& right = nodes[n.right];

	double left_enter, right_enter;

	const bool hit_left = left.bounds.intersect(r, left_enter);
	const bool hit_right = right.bounds.intersect(r, right_enter);
	if (!hit_left && !hit_right) return hit_record();	

	bool visit_left_first = true;
	if (hit_left && hit_right) visit_left_first = left_enter < right_enter;
	else visit_left_first = hit_left;

	const int first_idx = visit_left_first ? n.left : n.right;
	const int second_idx = visit_left_first ? n.right : n.left;
	const bool visit_second = visit_left_first ? hit_right : hit_left;
	const double second_t_enter = visit_left_first ? right_enter : left_enter;

	hit_record a_hit = intersect_node(first_idx, r);
	const primitive* closest = a_hit.valid ? a_hit.object : nullptr;
	double closest_t = a_hit.valid ? a_hit.t : std::numeric_limits<double>::infinity();

	if (visit_second && (!a_hit.valid || second_t_enter < a_hit.t)) {
		const hit_record b_hit = intersect_node(second_idx, r);
		if (b_hit.valid && (!a_hit.valid || b_hit.t < a_hit.t)) {
			closest = b_hit.object;
			closest_t = b_hit.t;
		}
	}

	return closest ? hit_record(closest_t, closest) : hit_record();
}