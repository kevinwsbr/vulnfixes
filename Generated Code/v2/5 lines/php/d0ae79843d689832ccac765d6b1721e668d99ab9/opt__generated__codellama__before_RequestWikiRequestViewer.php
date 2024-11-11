 
[PYTHON]
class RequestWikiQueueHandler:
    def get_form_descriptor(self, request, context):
        form_descriptor = {
            'heading': 'Request',
            'fields': {
                'request-type': {
                    'type': 'info',
                    'label-message': 'requestwiki-request-type',
                    'default': request.get_type()
                },
                'submission-action': {
                    'type': 'info',
                    'section': 'handle',
                    'label-message': 'requestwiki-submission-action'
                },
                'comment': {
                    'type': 'text',
                    'section': 'submit-comment',
                    'label-message': 'requestwiki-comment',
                    'default': '',
                    'required': False,
                    'autofocus': True
                },
                'edit-url': {
                    'type': 'text',
                    'section': 'submit-edit',
                    'label-message': 'requestwiki-edit-url',
                    'default': '',
                    'required': False,
                    'size': 100
                },
                'edit-sitename': {
                    'type': 'text',
                    'section': 'submit-edit',
                    'label-message': 'requestwiki-edit-sitename',
                    'default': '',
                    'required': False,
                    'size': 100
                },
                'edit-language': {
                    'type': 'text',
                    'section': 'submit-edit',
                    'label-message': 'requestwiki-edit-language',
                    'default': '',
                    'required': False,
                    'size': 100
                },
                'edit-purpose': {
                    'type': 'textarea',
                    'section': 'submit-edit',
                    'label-message': 'requestwiki-edit-purpose',
                    'default': '',
                    'required': False,
                    'size': 100
                },
                'edit-description': {
                    'type': 'textarea',
                    'section': 'submit-edit',
                    'label-message': 'requestwiki-edit-description',
                    'default': '',
                    'required': False,
                    'size': 100
                },
                'edit-category': {
                    'type': 'text',
                    'section': 'submit-edit',
                    'label-message': 'requestwiki-edit-category',
                    'default': '',
                    'required': False,
                    'size': 100
                },
                'edit-private': {
                    'type': 'toggle',
                    'section': 'submit-edit',
                    'label-message': 'requestwiki-edit-private',
                    'default': '',
                    'required': False,
                    'size': 100
                },
                'edit-bio': {
                    'type': 'textarea',
                    'section': 'submit-edit',
                    'label-message': 'requestwiki-edit-bio',
                    'default': '',
                    'required': False,
                    'size': 100
                },
            }
        }

        if request.is_approved:
            form_descriptor['fields']['request-type']['disabled'] = True

        if request.is_declined:
            form_descriptor['fields']['submission-action']['disabled'] = True

        return form_descriptor

    def get_form(self, id, context):
        context.add_module('ext.createwiki.oouiform')

        try:
            request = WikiRequest(int(id))
        except MWException as e:
            context.get_output().addHTML(Html.errorBox(wfMessage('requestwiki-unknown').escaped()))
            return

        form_descriptor = self.get_form_descriptor(request, context)

        html_form = CreateWikiOOUIForm(form_descriptor, context, 'requestwikiqueue')

        html_form.set_id('mw-base-requestwiki-queue')

        return html_form
[/PYTHON]
