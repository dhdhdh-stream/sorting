#ifndef OBS_BRANCH_NODE_H
#define OBS_BRANCH_NODE_H

class ObsBranchNode : public AbstractObsNode {
public:
	ObsBranchNetwork* original_network;
	ObsBranchNetwork* branch_network;

	int original_next_node_id;
	AbstractObsNode* original_next_node;
	int branch_next_node_id;
	AbstractObsNode* branch_next_node;

	
};

#endif /* OBS_BRANCH_NODE_H */