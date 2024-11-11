// Create a new transaction object
FlatpakTransaction *transaction = flatpak_cli_transaction_new(...);

// Execute the transaction
flatpak_cli_transaction_run(transaction, NULL, NULL);
