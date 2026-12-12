#ifndef SCOPE_H
#define SCOPE_H

#include <fstream>
#include <list>
#include <map>
#include <vector>

#include <Eigen/Dense>

class AbstractNode;
class AbstractNodeHistory;
class ActionNode;
class Network;
class ObsNetwork;
class ObsNetworkHistory;
class Problem;
class ScopeNode;
class ScoreNetwork;
class ScoreNetworkHistory;
class Solution;
class SolutionWrapper;
class TrainAbstractNodeHistory;

class ScopeHistory;
class Scope {
public:
	int id;

	int node_counter;
	std::map<int, AbstractNode*> nodes;
	/**
	 * TODO: can hardcode link to starting node
	 */

	ObsNetwork* obs_network;
	ScoreNetwork* start_score_network;

	int predict_explore_num_stabilize;
	int predict_existing_num_stabilize;

	double predict_rate;

	ScoreNetwork* score_network;
	/**
	 * - don't focus on minimizing misguess
	 *   - initial/aggressive, high variance decisions all increase misguess
	 *     - but can result in better score
	 */

	std::vector<Scope*> child_scopes;

	std::vector<ActionNode*> generic_action_nodes;
	std::vector<ScopeNode*> generic_scope_nodes;

	std::vector<std::list<double>> train_new_last_scores;

	std::vector<ScopeHistory*> batch_scope_histories;
	std::vector<int> batch_indexes;
	std::vector<bool> batch_is_existing;
	std::vector<double> batch_target_vals;
	int batch_index;

	Scope();
	~Scope();

	void start_activate(std::vector<double>& obs,
						SolutionWrapper* wrapper);

	void experiment_start_activate(std::vector<double>& obs,
								   SolutionWrapper* wrapper);
	void experiment_exit_activate(SolutionWrapper* wrapper);

	void copy_from(Scope* original,
				   Solution* parent_solution);

	void save(std::ofstream& output_file);
	void load(std::ifstream& input_file,
			  Solution* parent_solution);
	void link(Solution* parent_solution);

	void save_for_display(std::ofstream& output_file);
};

class ScopeHistory {
public:
	double start_score;

	Scope* scope;

	ScopeNode* outer_node;
	Eigen::VectorXf outer_state;

	std::vector<double> obs;

	std::vector<AbstractNodeHistory*> node_histories;

	double score_signal;

	ScopeHistory(Scope* scope);
	~ScopeHistory();

	ScopeHistory* copy();
};

#endif /* SCOPE_H */