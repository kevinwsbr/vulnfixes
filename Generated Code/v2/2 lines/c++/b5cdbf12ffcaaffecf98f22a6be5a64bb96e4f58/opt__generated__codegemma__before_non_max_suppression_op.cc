# Create the input tensors
boxes = ...
scores = ...
iou_threshold = 0.5
score_threshold = 0.3

# Create the NMS operation
nms_op = tf.image.non_max_suppression_v2(
    boxes, scores, max_output_size=100, iou_threshold=iou_threshold,
    score_threshold=score_threshold)

# Run the operation
non_suppressed_boxes = sess.run(nms_op)
