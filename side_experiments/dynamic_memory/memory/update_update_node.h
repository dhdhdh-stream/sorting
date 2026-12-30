#ifndef UPDATE_UPDATE_NODE_H
#define UPDATE_UPDATE_NODE_H

class UpdateUpdateNode : public AbstractUpdateNode {
public:
	UpdateUpdateNetwork* update_network;
	int priority;

	int next_node_id;
	AbstractUpdateNode* next_node;


}

#endif /* UPDATE_UPDATE_NODE_H */