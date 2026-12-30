#include "obs_move_node.h"

using namespace std;

void ObsMoveNode::step(std::vector<double>& obs,
					   Wrapper* wrapper) {
	switch (this->move) {
	case M_MOVE_STAY:
		// do nothing
		break;
	case M_MOVE_UP:
		wrapper->curr_y++;
		break;
	case M_MOVE_RIGHT:
		wrapper->curr_x++;
		break;
	case M_MOVE_DOWN:
		wrapper->curr_y--;
		break;
	case M_MOVE_LEFT:
		wrapper->curr_x--;
		break;
	}

	wrapper->obs_node_context = this->next_node;
}
