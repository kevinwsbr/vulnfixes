<?php
/**
 * @license http://www.mailcleaner.net/open/licence_en.html Mailcleaner Public License
 * @package mailcleaner
 * @author Olivier Diserens
 * @copyright 2009, Olivier Diserens
 * 
 * controller for interface users
 */

class UserController extends Zend_Controller_Action
{
    public function loginAction()
    {
        $t = Zend_Registry::get('translate');
        $this->view->headTitle($t->_('login'));
        $this->view->layout()->setLayout('basic');
        
        $auth = Zend_Auth::getInstance();
        if ($auth->hasIdentity()) {
            $this->_redirect('/index');
        }

        $request = $this->getRequest();
        $redirect = $request->getPost('redirect');
        if (empty($redirect)) {
            $redirect = $request->getServer('REQUEST_URI');
        }
        if (empty($redirect)) {
            $redirect = '/index';
        }
        $redirect = filter_var($redirect, FILTER_SANITIZE_URL);

        $form = new Default_Form_Login();
        if ($request->getParam('message')) {
            $form->addErrorMessage($request->getParam('message'));
        }
        
        if ($request->isPost() && $form->isValid($request->getPost())) {
            $authAdapter = new Zend_Auth_Adapter_DbTable(
                Zend_Registry::get('writedb'),
                'administrator',
                'username',
                'password',
                'ENCRYPT(?, SUBSTRING(password,1,2))'
            );   

            $givenusername = $request->getPost('username');
            $givenpassword = $request->getPost('password');
            $authAdapter->setIdentity($givenusername)->setCredential($givenpassword);

            $result = $auth->authenticate($authAdapter);
            if ($result->isValid()) {
                $user = new Default_Model_Administrator();
                $user->find($givenusername);
                Zend_Registry::set('user', $user);
                $user->checkPasswordEncryptionSheme($givenpassword);
                $this->_redirect($redirect);
            } else {
                $form->addError('badCredentials');
            }
        } elseif ($request->isPost()) {
            $form->addError('badDataGiven');
        }

        $this->view->error = '';
        if (count($form->getErrorMessages()) > 0) {
            $this->view->error = $t->_(array_pop($form->getErrorMessages()));
        }
        $this->view->form = $form;
        $this->view->headLink()->appendStylesheet($this->view->css_path.'/login.css');
    }
    
    public function logoutAction()
    {
        $auth = Zend_Auth::getInstance();
        $auth->clearIdentity();
        $this->_helper->getHelper('Redirector')->gotoSimple('login', 'user', null, array('message' => 'loggedOut'));
    }

    protected function setupSearchFields($request, $view) 
    {
        $view->email = filter_var($request->getParam('email'), FILTER_SANITIZE_EMAIL);
        $view->domain = filter_var($request->getParam('domain'), FILTER_SANITIZE_STRING);
        $view->username = filter_var($request->getParam('username'), FILTER_SANITIZE_STRING);
        $view->page = filter_var($request->getParam('page'), FILTER_SANITIZE_NUMBER_INT);
    }
    
    public function searchAction()
    {
        $layout = Zend_Layout::getMvcInstance();
        $view = $layout->getView();
        $layout->disableLayout();
        $view->addScriptPath(Zend_Registry::get('ajax_script_path')); 
        
        $request = $this->getRequest();
        
        require_once('ManageuserController.php');
        ManageuserController::searchUserOrEmails($request, $view);
    }
}
