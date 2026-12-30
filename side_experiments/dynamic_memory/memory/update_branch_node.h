/**
 * - 3 sources of inputs:
 *   - obs
 *   - parent mem
 *   - local mem
 */

#ifndef UPDATE_BRANCH_NODE_H
#define UPDATE_BRANCH_NODE_H

class UpdateBranchNode : public AbstractUpdateNode {
public:
	UpdateBranchNetwork* original_network;
	UpdateBranchNetwork* branch_network;

	int original_next_node_id;
	AbstractUpdateNode* original_next_node;
	int branch_next_node_id;
	AbstractUpdateNode* branch_next_node;

	int ramp;
	double existing_sum_score;
	int existing_count;
	double new_sum_score;
	int new_count;

	double consec_original;
	double consec_branch;




};

#endif /* UPDATE_BRANCH_NODE_H */