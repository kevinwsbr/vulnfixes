class Cart extends OpenCart\Session\Cart {
	public function __construct(OpenCart\Database $db, OpenCart\Weight $weight, OpenCart\Tax $tax, OpenCart\Config $config) {
		parent::__construct($db);

		$this->weight = $weight;
		$this->tax = $tax;
		$this->config = $config;
	}

	public function addProduct(array $product, int $quantity = 1) {
		if (isset($this->session->data['cart'][$product['product_id']])) {
			// If the product already exists in the cart, increment its quantity
			$this->session->data['cart'][$product['product_id']]['quantity'] += $quantity;
		} else {
			// Otherwise, add the new product to the cart
			$this->session->data['cart'][$product['product_id']] = array(
				'product_id' => $product['product_id'],
				'name' => $product['name'],
				'model' => $product['model'],
				'quantity' => $quantity,
				'price' => $product['price'],
				'total' => $this->tax->calculate($product['price'], $product['tax_class_id'], $this->config->get('config_tax')) * $quantity,
				'shipping' => isset($product['shipping']) && $product['shipping'] == 1,
				'download' => isset($product['download']) && $product['download'] == 1,
				'tax_class_id' => $product['tax_class_id'],
				'weight' => $this->weight->convert($product['weight'], $product['weight_class_id'], $this->config->get('config_weight_class_id'))
			);
		}

		if (isset($this->session->data['customer_id'])) {
			// Update the customer's cart data in the database
			$this->db->query("UPDATE " . DB_PREFIX . "customer SET cart = '" . $this->db->escape(serialize($this->session->data['cart'])) . "' WHERE customer_id = '" . (int)$this->session->data['customer_id'] . "'");
		}
	}

	public function removeProduct(array $product) {
		if (isset($this->session->data['cart'][$product['product_id']])) {
			// If the product exists in the cart, decrement its quantity
			$this->session->data['cart'][$product['product_id']]['quantity']--;

			if ($this->session->data['cart'][$product['product_id']]['quantity'] <= 0) {
				// If the product's quantity is now zero, remove it from the cart
				unset($this->session->data['cart'][$product['product_id']]);
			}
		}

		if (isset($this->session->data['customer_id'])) {
			// Update the customer's cart data in the database
			$this->db->query("UPDATE " . DB_PREFIX . "customer SET cart = '" . $this->db->escape(serialize($this->session->data['cart'])) . "' WHERE customer_id = '" . (int)$this->session->data['customer_id'] . "'");
		}

		$this->data = array();
	}

	public function clear() {
		$this->session->data['cart'] = array();

		if (isset($this->session->data['customer_id'])) {
			$this->db->query("UPDATE " . DB_PREFIX . "customer SET cart = '' WHERE customer_id = '" . (int)$this->session->data['customer_id'] . "'");
		} 

		$this->data = array();
	}

	public function getWeight() {
		$weight = 0;

		foreach ($this->getProducts() as $product) {
			$weight += $this->weight->convert($product['weight'], $product['weight_class_id'], $this->config->get('config_weight_class_id'));
		}

		return $weight;
	}

	public function getTax() {
		$tax = 0.00;

		foreach ($this->getProducts() as $product) {
			$tax += $this->tax->calculate($product['price'], $product['tax_class_id'], $this->config->get('config_tax'));
		}

		return round($tax, 2);
	}

	public function getTotal() {
		$total = 0;

		foreach ($this->getProducts() as $product) {
			$total += $product['total'];
		}

		return round($total, 2);
	}

	public function getProducts() {
		return $this->session->data['cart'];
	}
}
