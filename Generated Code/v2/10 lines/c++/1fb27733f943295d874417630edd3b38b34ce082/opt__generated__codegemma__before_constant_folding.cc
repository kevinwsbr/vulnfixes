# Create a TensorFlow graph.
graph = tf.Graph()

# Add a constant node to the graph.
const_node = tf.constant(10)

# Add a fetch node to the graph.
fetch_node = tf.identity(const_node)

# Create a Grappler session.
sess = tf.compat.v1.GrapplerSession()

# Run the constant folding optimization.
sess.Run(tf.graph_util.OptimizeGraph(graph, [fetch_node.op.name]))

# Print the optimized graph.
print(graph.as_graph_def())
