#ifndef OBS_MOVE_NODE_H
#define OBS_MOVE_NODE_H

class ObsMoveNode : public AbstractObsNode {
public:
	int move;

	int next_node_id;
	AbstractObsNode* next_node;

};

#endif /* OBS_MOVE_NODE_H */