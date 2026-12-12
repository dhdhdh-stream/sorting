/**
 * - don't have paths specifically for explore
 *   - i.e., don't separately optimize for explore and eval
 *     - can easily destroy progress for each other
 */

#ifndef BRANCH_NODE_H
#define BRANCH_NODE_H

#include <fstream>
#include <vector>

#include "abstract_node.h"

class Network;
class Problem;
class ScopeHistory;
class ScoreNetwork;
class Solution;
class SolutionWrapper;

const int CONSEC_DEPRECATE_LIMIT = 4000;

class BranchNodeHistory;
class BranchNode : public AbstractNode {
public:
	Network* original_score_network;
	Network* branch_score_network;

	ScoreNetwork* branch_predict_network;
	/**
	 * - <-1.0 if original, >1.0 if branch
	 * - backprop errors to force state to capture how decision is made(?)
	 */

	int original_next_node_id;
	AbstractNode* original_next_node;
	int branch_next_node_id;
	AbstractNode* branch_next_node;

	int ramp;
	double existing_sum_score;
	int existing_count;
	double new_sum_score;
	int new_count;

	bool was_signal;

	int consec_original;
	int consec_branch;

	double original_average_instances_per_hit;
	double original_average_instances_per_run;
	double original_val_average;
	std::vector<AbstractExperiment*> original_experiments;
	double branch_average_instances_per_hit;
	double branch_average_instances_per_run;
	double branch_val_average;
	std::vector<AbstractExperiment*> branch_experiments;

	int original_curr_num_instances;
	int branch_curr_num_instances;

	std::vector<Eigen::VectorXf> original_state_histories;
	std::vector<std::vector<double>> original_obs_histories;
	std::vector<double> original_improvement_histories;
	int original_index;
	std::vector<Eigen::VectorXf> branch_state_histories;
	std::vector<std::vector<double>> branch_obs_histories;
	std::vector<double> branch_improvement_histories;
	int branch_index;

	BranchNode();
	~BranchNode();

	void step(std::vector<double>& obs,
			  int& action,
			  bool& is_next,
			  SolutionWrapper* wrapper);

	void experiment_step(std::vector<double>& obs,
						 int& action,
						 bool& is_next,
						 SolutionWrapper* wrapper);

	void train_step(AbstractNodeHistory* history,
					Eigen::VectorXf& state,
					std::vector<TrainAbstractNodeHistory*>& train_node_histories);
	void train_predict_step(AbstractNodeHistory* history,
							Eigen::VectorXf& state,
							std::vector<TrainAbstractNodeHistory*>& train_node_histories);

	void predict_step(Eigen::VectorXf& state,
					  AbstractNode*& node_context);

	void copy_from(BranchNode* original,
				   Solution* parent_solution);

	void save(std::ofstream& output_file);
	void load(std::ifstream& input_file,
			  Solution* parent_solution);
	void link(Solution* parent_solution);

	void save_for_display(std::ofstream& output_file);
};

class BranchNodeHistory : public AbstractNodeHistory {
public:
	bool is_branch;

	BranchNodeHistory(BranchNode* node);

	AbstractNodeHistory* copy();
};

class TrainPredictBranchNodeHistory : public TrainAbstractNodeHistory {
public:
	bool is_branch;

	TrainPredictBranchNodeHistory(BranchNode* branch_node);

	void backprop(Eigen::VectorXf& state_error);
	void update(int iter_index);
};

#endif /* BRANCH_NODE_H */