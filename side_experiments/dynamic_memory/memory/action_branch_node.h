#ifndef ACTION_BRANCH_NODE_H
#define ACTION_BRANCH_NODE_H

class ActionBranchNode : public AbstractActionNode {
public:
	ActionBranchNetwork* original_network;
	ActionBranchNetwork* branch_network;

	int original_next_node_id;
	AbstractActionNode* original_next_node;
	int branch_next_node_id;
	AbstractActionNode* branch_next_node;

	int ramp;
	double existing_sum_score;
	int existing_count;
	double new_sum_score;
	int new_count;

	double consec_original;
	double consec_branch;


};

#endif /* ACTION_BRANCH_NODE_H */