#ifndef UPDATE_PATH_NODE_H
#define UPDATE_PATH_NODE_H

class UpdatePathNode : public AbstractUpdateNode {
public:
	UpdatePath* path;

	int next_node_id;
	AbstractUpdateNode* next_node;


};

#endif /* UPDATE_PATH_NODE_H */