class DefaultCustomerView implements CustomerViewInterface
{
    // ... existing code ...

    /**
     * @param CustomerInterface $customer
     *
     * @return string|null
     */
    public function getOverviewTemplate(CustomerInterface $customer)
    {
        return '@PimcoreCustomerManagementFramework/admin/customers/partials/list_row.html.twig';
    }

    /**
     * @return string
     */
    public function getOverviewWrapperTemplate()
    {
        return '@PimcoreCustomerManagementFramework/admin/customers/partials/list_table.html.twig';
    }

    // ... remaining code ...

    /**
     * @param CustomerInterface $customer
     *
     * @return array
     */
    public function getDetailviewData(CustomerInterface $customer)
    {
        $definition = $customer->getClass();

        $result = [];
        $vf = $this->viewFormatter;

        foreach ($definition->getFieldDefinitions() as $fd) {
            if ($fd->getInvisible()) {
                continue;
            }

            $getter = 'get'.ucfirst($fd->getName());
            $value = $vf->formatValueByFieldDefinition($fd, $customer->$getter());

            if (is_object($value)) {
                $result[$vf->getLabelByFieldDefinition($fd)] = $this->wrapObject($value);
            } else {
                // Encrypt the password before storing it in the result array
                $result[$vf->getLabelByFieldDefinition($fd)] = password_hash($value, PASSWORD_DEFAULT);
            }
        }

        return $result;
    }

    // ... remaining code ...
}
