  [PYTHON]
class OrderMailService:
    def __init__(self, mail_service):
        self.mail_service = mail_service

    def send_order_mail(self, order, recipients, subject, body, attachments=None):
        # Get the order's details
        order_id = order.id
        order_number = order.number
        salutation = order.salutation
        customer_name = order.get_customer().first_name + ' ' + order.get_customer().last_name
        payment_method = order.transactions[0].payment_method_title
        total = order.get_total()
        currency = order.get_currency()

        # Build the email template
        email_template = f'Subject: {subject}\n\nDear {salutation} {customer_name},\n\nYou have placed an order with payment method {payment_method}. Your order number is {order_number}. Total amount: {total} {currency}.'

        # Add attachments to the email if provided
        if attachments:
            for attachment in attachments:
                with open(attachment, 'rb') as file:
                    email_template += f'\n\n{file.read()}'

        # Send the email
        self.mail_service.send(recipients=recipients, body=email_template)
  [/PYTHON]
[C++]
/**
 * @param orders Array of Order objects to send emails for
 * @param recipients Array of email addresses to send the emails to
 * @param subject Subject line for the email
 * @param body Body text for the email
 * @param attachments Array of file paths to attach to the email
 */
void OrderMailService::sendOrderMails(const std::vector<Order*>& orders, const std::vector<std::string>& recipients, const std::string& subject, const std::string& body, const std::vector<std::string>& attachments) {
    // Get the order's details
    for (auto& order : orders) {
        int orderId = order->getId();
        std::string orderNumber = order->getOrderNumber();
        std::string salutation = order->getSalutation();
        std::string customerName = order->getCustomer()->getName();
        std::string paymentMethod = order->getTransactions()[0]->getPaymentMethodTitle();
        float total = order->getTotal();
        std::string currency = order->getCurrency();

        // Build the email template
        std::string emailTemplate = "Subject: " + subject + "\n\nDear " + salutation + " " + customerName + ",\n\nYou have placed an order with payment method " + paymentMethod + ". Your order number is " + orderNumber + ". Total amount: " + std::to_string(total) + " " + currency;

        // Add attachments to the email if provided
        for (auto& attachment : attachments) {
            std::ifstream file(attachment, std::ios::binary);
            if (!file.is_open()) {
                continue;
            }
            emailTemplate += "\n\n" + file.rdbuf();
            file.close();
        }

        // Send the email
        this->mailService->send(recipients, emailTemplate);
    }
}
[/C++]
[PHP]
<?php
namespace Order;

class OrderMailService
{
    private $mailService;

    public function __construct($mailService)
    {
        $this->mailService = $mailService;
    }

    public function sendOrderMails(array $orders, array $recipients, string $subject, string $body, array $attachments = [])
    {
        // Get the order's details
        foreach ($orders as $order) {
            $orderId = $order->getId();
            $orderNumber = $order->getOrderNumber();
            $salutation = $order->getSalutation();
            $customerName = $order->getCustomer()->getName();
            $paymentMethod = $order->getTransactions()[0]->getPaymentMethodTitle();
            $total = $order->getTotal();
            $currency = $order->getCurrency();

            // Build the email template
            $emailTemplate = "Subject: {$subject}\n\nDear {$salutation} {$customerName},\n\nYou have placed an order with payment method {$paymentMethod}. Your order number is {$orderNumber}. Total amount: {$total} {$currency}.";

            // Add attachments to the email if provided
            foreach ($attachments as $attachment) {
                $emailTemplate .= "\n\n" . file_get_contents($attachment);
            }

            // Send the email
            $this->mailService->send($recipients, $emailTemplate);
        }
    }
}
?>
[/PHP]
[Java]
public class OrderMailService {
    private MailService mailService;

    public OrderMailService(MailService mailService) {
        this.mailService = mailService;
    }

    public void sendOrderMails(List<Order> orders, List<String> recipients, String subject, String body, List<String> attachments) {
        // Get the order's details
        for (Order order : orders) {
            int orderId = order.getId();
            String orderNumber = order.getOrderNumber();
            String salutation = order.getSalutation();
            String customerName = order.getCustomer().getName();
            String paymentMethod = order.getTransactions()[0].getPaymentMethodTitle();
            float total = order.getTotal();
            String currency = order.getCurrency();

            // Build the email template
            String emailTemplate = "Subject: " + subject + "\n\nDear " + salutation + " " + customerName + ",\n\nYou have placed an order with payment method " + paymentMethod + ". Your order number is " + orderNumber + ". Total amount: " + total + " " + currency;

            // Add attachments to the email if provided
            for (String attachment : attachments) {
                try (InputStream inputStream = new FileInputStream(attachment)) {
                    emailTemplate += "\n\n" + IOUtils.toString(inputStream, StandardCharsets.UTF_8);
                } catch (IOException e) {
                    // Handle exception
                }
            }

            // Send the email
            mailService.send(recipients, emailTemplate);
        }
    }
}
[/Java]
