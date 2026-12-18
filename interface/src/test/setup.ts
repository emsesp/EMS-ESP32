import { i18nObject } from 'i18n/i18n-util';
import { loadLocale } from 'i18n/i18n-util.sync';
import { setValidatorLL } from 'validators/messages';

loadLocale('en');
setValidatorLL(i18nObject('en'));
