#ifndef ACTION_MOVE_NODE_H
#define ACTION_MOVE_NODE_H

class ActionMoveNode : public AbstractActionNode {
public:
	int move;

	int next_node_id;
	AbstractActionNode* next_node;

};

#endif /* ACTION_MOVE_NODE_H */