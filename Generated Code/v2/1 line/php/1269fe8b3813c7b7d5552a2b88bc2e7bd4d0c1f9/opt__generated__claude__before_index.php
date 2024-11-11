<?php

/**
 * This is the index-action (default), it will display an error depending on a given parameters
 *
 * @author Tijs Verkoyen <tijs@sumocoders.be>
 * @author Davy Hellemans <davy.hellemans@netlash.com>
 */
class BackendErrorIndex extends BackendBaseActionIndex
{
    /**
     * Execute the action
     */
    public function execute()
    {
        parent::execute();
        $this->parse();
        $this->display();
    }

    /**
     * Parse the correct messages into the template
     */
    protected function parse()
    {
        parent::parse();

        // grab the error-type from the parameters
        $errorType = $this->getParameter('type');

        // set correct headers
        switch($errorType)
        {
            case 'module-not-allowed':
            case 'action-not-allowed':
                SpoonHTTP::setHeadersByCode(403);
                break;

            case 'not-found':
                SpoonHTTP::setHeadersByCode(404);
                break;

            default:
                SpoonHTTP::setHeadersByCode(400);
                break;
        }

        // querystring provided?
        if($this->getParameter('querystring') !== null)
        {
            // split into file and parameters
            $chunks = explode('?', $this->getParameter('querystring'), 2);

            // get extension
            $extension = pathinfo($chunks[0], PATHINFO_EXTENSION);

            // if the file has an extension it is a non-existing-file
            if($extension !== '')
            {
                // set correct headers
                SpoonHTTP::setHeadersByCode(404);

                // give a nice error, so we can detect which file is missing
                echo 'Requested file not found.';

                // stop script execution
                exit;
            }
        }

        // assign the correct message into the template
        $this->tpl->assign('message', BL::err(preg_replace('/[^a-zA-Z0-9\-]/', '', $errorType)));
    }
}
